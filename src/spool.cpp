#include "spool.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>

namespace uqbit {

static bool soundId(const QString &id)
{
    static const QRegularExpression hex("^([0-9a-f]{40}|[0-9a-f]{64})$");
    return hex.match(id).hasMatch();
}

bool leaveNote(const QString &dir, const QString &name, const QString &path, const QString &id)
{
    const QString key = id.toLower();
    if (!soundId(key) || !QDir().mkpath(dir))
        return false;
    QSaveFile out(dir + '/' + key + ".json");
    if (!out.open(QIODevice::WriteOnly))
        return false;
    out.write(QJsonDocument(QJsonObject{{"name", name}, {"path", path}, {"id", key}}).toJson(QJsonDocument::Compact));
    return out.commit();
}

QList<Note> takeNotes(const QString &dir, const std::function<bool(const QString &)> &allowed)
{
    QList<Note> out;
    const QFileInfoList files = QDir(dir).entryInfoList(QDir::Files | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                                                        QDir::Time | QDir::Reversed);
    for (const QFileInfo &info : files) {
        QByteArray text;
        // Not through a link, and not a file made to be huge.
        if (!info.isSymLink() && info.size() <= 64 * 1024 && out.size() < 500) {
            QFile f(info.absoluteFilePath());
            if (f.open(QIODevice::ReadOnly))
                text = f.readAll();
        }
        QFile::remove(info.absoluteFilePath());
        const QJsonObject j = QJsonDocument::fromJson(text).object();
        Note n{j.value("name").toString().left(300).remove(QRegularExpression("[\\x00-\\x1f]")),
               QDir::cleanPath(j.value("path").toString()), j.value("id").toString()};
        // Where the path really leads: a link the engine made inside a download can't send
        // the scanner (which runs with your rights) through the rest of your home folder.
        const QString real = QFileInfo(n.path).canonicalFilePath();
        if (!soundId(n.id) || info.fileName() != n.id + ".json" || !QDir::isAbsolutePath(n.path)
            || real.isEmpty() || !allowed(n.path) || !allowed(real))
            continue;
        out << n;
    }
    return out;
}

} // namespace uqbit
