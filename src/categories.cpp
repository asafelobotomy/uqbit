#include "categories.h"

#include <QHash>
#include <QJsonObject>
#include <QRegularExpression>

namespace uqbit {

namespace {

struct Kind {
    const char *category;
    const char *extensions; // space-separated, lower case
};

const Kind kKinds[] = {
    {"Films", "mkv mp4 avi mov wmv m4v mpg mpeg ts m2ts webm flv vob ogv divx"},
    {"Music", "mp3 flac ogg opus m4a aac wav wma ape alac aiff dsf cue mka"},
    {"Books", "epub mobi azw azw3 pdf djvu cbz cbr fb2 lit m4b"},
    {"Software", "exe msi dmg pkg deb rpm appimage apk flatpak iso img msu jar run"},
    {"Games", "nsp xci nes sfc smc gba gbc gb nds 3ds cia wad wbfs rvz gcm chd pbp z64 n64 v64"},
    {"Pictures", "jpg jpeg png gif webp bmp tiff tif raw cr2 nef arw heic psd svg"},
};

const QHash<QString, QString> &byExtension()
{
    static const QHash<QString, QString> map = [] {
        QHash<QString, QString> m;
        for (const Kind &k : kKinds)
            for (const QString &e : QString::fromLatin1(k.extensions).split(' '))
                m.insert(e, QString::fromLatin1(k.category));
        return m;
    }();
    return map;
}

bool has(const QString &name, const char *pattern)
{
    return QRegularExpression(QString::fromLatin1(pattern),
                              QRegularExpression::CaseInsensitiveOption)
        .match(name).hasMatch();
}

const char kEpisode[] = "(^|[^a-z0-9])(s\\d{1,2}[ ._-]?e\\d{1,3}|s\\d{1,2}|\\d{1,2}x\\d{2,3}|"
                        "season[ ._-]?\\d{1,2}|complete[ ._-]series)([^a-z0-9]|$)";
const char kVideo[] = "(^|[^a-z0-9])(2160p|1080p|1080i|720p|480p|x26[45]|h\\.?26[45]|hevc|bluray|"
                      "blu-ray|bdrip|brrip|web-?dl|webrip|hdtv|dvdrip|remux|hdrip|xvid)([^a-z0-9]|$)";
const char kMusic[] = "(^|[^a-z0-9])(flac|mp3|320kbps|v0|discography|album|ost|vinyl|24bit)([^a-z0-9]|$)";
const char kBooks[] = "(^|[^a-z0-9])(epub|mobi|azw3|ebook|e-book|audiobook|pdf|comics?)([^a-z0-9]|$)";
const char kGames[] = "(^|[^a-z0-9])(fitgirl|dodi|gog|repack|codex|skidrow|plaza|nsw|switch|ps[2345]|"
                      "xbox360|romset|roms)([^a-z0-9]|$)";
const char kSoftware[] = "(^|[^a-z0-9])(x64|x86_64|amd64|arm64|aarch64|i686|win(dows)?[ ._-]?(7|8|10|11)?|"
                         "macos|linux|iso|portable|keygen|setup|installer)([^a-z0-9]|$)";

QString fromName(const QString &name)
{
    if (has(name, kEpisode))
        return QStringLiteral("TV");
    if (has(name, kVideo))
        return QStringLiteral("Films");
    if (has(name, kGames))
        return QStringLiteral("Games");
    if (has(name, kMusic))
        return QStringLiteral("Music");
    if (has(name, kBooks))
        return QStringLiteral("Books");
    if (has(name, kSoftware))
        return QStringLiteral("Software");
    return {};
}

} // namespace

QStringList guessableCategories()
{
    return {QStringLiteral("Films"), QStringLiteral("TV"), QStringLiteral("Music"),
            QStringLiteral("Books"), QStringLiteral("Games"), QStringLiteral("Software"),
            QStringLiteral("Pictures")};
}

QString guessCategory(const QString &name, const QJsonArray &files)
{
    // What most of the bytes are; a file with no size counts as one byte.
    QHash<QString, double> bytes;
    double total = 0;
    int episodes = 0;
    for (const QJsonValue &v : files) {
        const QJsonObject f = v.toObject();
        // "name" in the engine's answers, "path" in a parsed .torrent file.
        const QString file = f.value("name").toString(f.value("path").toString());
        const double size = qMax(1.0, f.value("size").toDouble());
        total += size;
        const qsizetype dot = file.lastIndexOf('.');
        const QString kind = dot < 0 ? QString() : byExtension().value(file.mid(dot + 1).toLower());
        if (kind.isEmpty())
            continue;
        bytes[kind] += size;
        if (kind == QLatin1String("Films") && has(file, kEpisode))
            ++episodes;
    }
    QString best;
    for (auto it = bytes.cbegin(); it != bytes.cend(); ++it)
        if (best.isEmpty() || it.value() > bytes.value(best))
            best = it.key();
    const QString named = fromName(name);
    // Less than half the bytes are of a kind uQbit knows: the name decides.
    if (best.isEmpty() || bytes.value(best) * 2 < total)
        return named;
    if (best == QLatin1String("Films") && (episodes > 0 || named == QLatin1String("TV")))
        return QStringLiteral("TV");
    // An .iso or an installer is a game when the name says so.
    if (best == QLatin1String("Software") && named == QLatin1String("Games"))
        return named;
    return best;
}

bool validCategory(const QString &name)
{
    static const QRegularExpression ok(QStringLiteral("^[^\\\\/\\x00-\\x1f]{1,60}(/[^\\\\/\\x00-\\x1f]{1,60}){0,3}$"));
    return name == name.trimmed() && name.size() <= 60 && ok.match(name).hasMatch();
}

} // namespace uqbit
