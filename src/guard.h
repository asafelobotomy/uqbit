// Two small refusals that keep the engine's sandbox and its password where they belong.
#pragma once

#include <QString>

namespace uqbit {

/// Why the engine may not be given `folder` to save to, or "": the root, the home folder
/// itself, a folder that holds it, or a hidden folder in it (~/.ssh, ~/.config) would hand the
/// sandboxed engine everything the sandbox hides.
QString folderRefusal(const QString &folder);

/// The user id that listens on 127.0.0.1:`port` (or on every address), from the text of
/// /proc/net/tcp and /proc/net/tcp6; -1 when nothing does or the text can't be read.
int listenerUid(const QString &tcp, const QString &tcp6, int port);

/// Why uQbit won't send its password to `port`, or "": another user's program listens there.
QString portStranger(int port);

} // namespace uqbit
