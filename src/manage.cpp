// The App's side of categories, virus scans and tracker lists (the Settings dialog), and the
// sending of what's in the add sheet, each torrent with its category.
#include "app.h"
#include "guard.h"
#include "cli_util.h"
#include "categories.h"
#include "scan.h"
#include "trackers.h"
#include "trackersources.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QThreadPool>
#include <QUrl>

#include <memory>

namespace uqbit {

// ---- categories

QStringList App::guessable() const { return guessableCategories(); }

void App::applyCategories(const QJsonObject &md)
{
    const QJsonObject changed = md.value("categories").toObject();
    const QJsonArray removed = md.value("categories_removed").toArray();
    const bool full = md.value("full_update").toBool();
    if (!full && changed.isEmpty() && removed.isEmpty())
        return;
    QMap<QString, QString> all;
    if (!full)
        for (const QVariant &v : std::as_const(m_categories))
            all.insert(v.toMap().value("name").toString(), v.toMap().value("folder").toString());
    for (auto it = changed.begin(); it != changed.end(); ++it)
        all.insert(it.key(), it.value().toObject().value("savePath").toString());
    for (const QJsonValue &v : removed)
        all.remove(v.toString());
    QVariantList list;
    for (auto it = all.cbegin(); it != all.cend(); ++it)
        list.append(QVariantMap{{"name", it.key()}, {"folder", prettyFolder(it.value())}});
    if (list != m_categories) {
        m_categories = list;
        emit categoriesChanged();
    }
}

QString App::saveCategory(const QString &nameIn, const QString &folderIn)
{
    const QString name = nameIn.trimmed();
    if (!validCategory(name))
        return tr("A category's name is 1 to 60 characters, with no \\ and no / at its ends.");
    if (!m_client || m_status != "ready")
        return tr("The torrent engine isn't running yet");
    const QString folder = folderIn.startsWith(QLatin1String("file://")) ? QUrl(folderIn).toLocalFile()
                                                                         : expandHome(folderIn.trimmed());
    if (!folder.isEmpty() && !QDir::isAbsolutePath(folder))
        return tr("The folder must be a full path, such as ~/Films.");
    if (!folder.isEmpty() && !folderRefusal(folder).isEmpty())
        return folderRefusal(folder);
    auto send = [this, name, folder] {
        if (m_client)
            m_client->saveCategory(name, folder, [this](const Reply &r) { done(r, tr("Couldn't save the category")); });
    };
    // The sandboxed engine writes only where it was allowed to.
    if (folder.isEmpty() || !makeWritable(folder, send))
        send();
    return {};
}

void App::removeCategory(const QString &name)
{
    if (m_client)
        m_client->removeCategory(name, [this](const Reply &r) { done(r, tr("Couldn't remove the category")); });
}

void App::setCategory(const QStringList &hashes, const QString &category)
{
    if (m_client && !hashes.isEmpty())
        m_client->setCategory(hashes, category, [this](const Reply &r) {
            done(r, tr("Couldn't change the category"));
            refreshDetails();
        });
}

void App::setPendingName(int index, const QString &name)
{
    if (index < 0 || index >= m_pending.size())
        return;
    QVariantMap item = m_pending.at(index).toMap();
    // What the list will call it; the files and folders keep their names.
    const QString n = name.simplified().left(200);
    if (n.isEmpty() || n == item.value("name").toString())
        item.remove("rename");
    else
        item.insert("rename", n);
    m_pending[index] = item;
    emit pendingChanged();
}

void App::setPendingCategory(int index, const QString &category)
{
    if (index < 0 || index >= m_pending.size())
        return;
    QVariantMap item = m_pending.at(index).toMap();
    item.insert("category", category);
    m_pending[index] = item;
    emit pendingChanged();
}

void App::categorizeArrived()
{
    for (const QString &hash : QStringList(m_awaitingCategory)) {
        const QVariantMap t = m_torrents.get(hash);
        if (t.isEmpty())
            continue; // not in the list yet
        const QString state = t.value("state").toString();
        if (!t.value("category").toString().isEmpty() || !m_config.boolean("auto_category")) {
            m_awaitingCategory.removeAll(hash);
            continue;
        }
        if (state == QLatin1String("metaDL") || state == QLatin1String("forcedMetaDL")
            || t.value("size").toDouble() <= 0)
            continue;
        m_awaitingCategory.removeAll(hash);
        const QString name = t.value("name").toString();
        m_client->get("torrents/files", {{"hash", hash}}, [this, hash, name](const Reply &r) {
            if (!r.ok())
                return;
            const QString category = guessCategory(name, QJsonDocument::fromJson(r.body).array());
            if (!category.isEmpty())
                setCategory({hash}, category);
        });
    }
}

// ---- virus scans

void App::loadScans()
{
    QVariantMap scans;
    const QJsonObject all = scanRecords();
    for (auto it = all.begin(); it != all.end(); ++it) {
        QVariantMap rec = it.value().toObject().toVariantMap();
        rec.insert("text", scanSentence(it.value().toObject()));
        scans.insert(it.key(), rec);
    }
    if (scans != m_scans) {
        m_scans = scans;
        emit scansChanged();
    }
}

void App::findScanner()
{
    // May ask clamd whether it's there (a process): off the window's thread.
    QPointer<App> self(this);
    QThreadPool::globalInstance()->start([self] {
        const Scanner s = uqbit::findScanner();
        QMetaObject::invokeMethod(QCoreApplication::instance(), [self, s] {
            if (!self)
                return;
            const QVariantMap now{{"kind", s.kind}, {"title", s.title()}};
            if (now != self->m_scanner) {
                self->m_scanner = now;
                emit self->scannerChanged();
            }
        });
    });
}

void App::scanTorrent(const QString &hash)
{
    if (m_scanner.value("kind").toString().isEmpty()) {
        emit notice(tr("Install oysterAV or ClamAV to scan downloads"));
        return;
    }
    if (QProcess::startDetached(self(), {QStringLiteral("scan"), hash}))
        emit notice(tr("Scanning with %1…").arg(m_scanner.value("title").toString()));
    else
        emit notice(tr("Couldn't start the scan"));
}

// ---- tracker lists

QVariantMap App::trackers() const
{
    const QStringList on = m_config.text("tracker_sources").split(' ', Qt::SkipEmptyParts);
    QVariantList sources;
    for (const TrackerSource &s : trackerSources())
        sources.append(QVariantMap{{"id", QString::fromLatin1(s.id)},
                                   {"title", QString::fromLatin1(s.title)},
                                   {"about", tr(s.about)},
                                   {"on", on.contains(QLatin1String(s.id))}});
    const QFileInfo f(trackersPath());
    const bool any = !trackerListUrls(m_config).isEmpty();
    return {{"sources", sources},
            {"count", any ? int(storedTrackers().size()) : 0},
            {"updated", any && f.exists() ? f.lastModified().toString(Qt::ISODate) : QString()},
            {"updating", m_trackersUpdating},
            {"error", m_trackersError}};
}

void App::setTrackerSource(const QString &id, bool on)
{
    QStringList now;
    const QStringList had = m_config.text("tracker_sources").split(' ', Qt::SkipEmptyParts);
    // Kept in the order the lists are shown in.
    for (const TrackerSource &s : trackerSources()) {
        const QString sid = QString::fromLatin1(s.id);
        if (sid == id ? on : had.contains(sid))
            now << sid;
    }
    const QString e = setSetting(QStringLiteral("tracker_sources"), now.join(' '));
    if (!e.isEmpty())
        emit notice(e);
}

void App::updateTrackers()
{
    if (!m_client || m_status != "ready" || m_trackersUpdating)
        return;
    m_trackersUpdating = true;
    m_trackersTried = QDateTime::currentDateTime();
    emit trackersChanged();
    uqbit::updateTrackerLists(m_client, m_config, true, [this](const QString &error, int) {
        m_trackersUpdating = false;
        m_trackersError = error;
        emit trackersChanged();
    });
}

void App::refreshTrackers()
{
    // Daily, and only with lists set; a change of the lists fetches them at once. A failed
    // refresh keeps the last list and tries again in an hour, not every 5 s.
    if (trackerListUrls(m_config).isEmpty() || !trackersStale()
        || (m_trackersTried.isValid() && m_trackersTried.secsTo(QDateTime::currentDateTime()) < 3600))
        return;
    updateTrackers();
}

} // namespace uqbit
