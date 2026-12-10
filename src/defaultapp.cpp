#include "defaultapp.h"
#include "uqmimeapps.h"

// The mimeapps.list work is uQ's uq-qtapp kit (uqmimeapps); this file names uqbit's types.
namespace uqbit {

QStringList mimeTypes()
{
    return {QStringLiteral("application/x-bittorrent"), QStringLiteral("x-scheme-handler/magnet")};
}

QString userMimeappsPath() { return uqmimeapps::userPath(); }

QStringList systemMimeappsPaths() { return uqmimeapps::systemPaths(); }

QString defaultFor(const QString &mime, const QString &user, const QStringList &system)
{
    return uqmimeapps::defaultFor(mime, user, system);
}

QJsonObject defaultStatus(const QString &user, const QStringList &system)
{
    return uqmimeapps::status(mimeTypes(), kDesktopId, {{"torrent", "application/x-bittorrent"}, {"magnet", "x-scheme-handler/magnet"}}, user, system);
}

QString withDefaults(const QString &text, const QStringList &types, const QString &id)
{
    return uqmimeapps::withDefaults(text, types, id);
}

QString makeDefault(const QString &user) { return uqmimeapps::makeDefault(mimeTypes(), kDesktopId, user); }

} // namespace uqbit
