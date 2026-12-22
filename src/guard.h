// Two small refusals that keep the engine's sandbox and its password where they belong.
#pragma once

#include <QString>

class QUrlQuery;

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

/// Why a Web API call (`path`, `query`) is held back, or "": it would make the engine fetch
/// from the web outside its VPN binding while "VPN only" is on and the VPN is down.
QString heldOffVpn(const QString &path, const QUrlQuery &query);

} // namespace uqbit
