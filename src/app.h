// The glue between the window, the engine and the settings. QML sees it as `App`.
#pragma once

#include "client.h"
#include "config.h"
#include "hauler.h"
#include "theme.h"
#include "torrents.h"

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QQuickWindow>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <functional>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

namespace uqbit {

class App : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(uqbit::TorrentModel *torrents READ torrents CONSTANT)
    Q_PROPERTY(uqtheme::Watcher *theme READ theme CONSTANT)
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)
    /// Each setting's default: the settings window marks the ones that differ.
    Q_PROPERTY(QVariantMap defaults READ defaults CONSTANT)
    /// "starting", "ready", "missing" (no qbittorrent-nox) or "error".
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(QString engineVersion READ engineVersion NOTIFY statusChanged)
    Q_PROPERTY(bool isDefault READ isDefault NOTIFY defaultChanged)
    Q_PROPERTY(QString version READ version CONSTANT)
    /// The torrent the side panel shows ("" for none), and what the engine says about it:
    /// {props: {...}, files: [...], trackers: [...]}.
    Q_PROPERTY(QString selected READ selected WRITE select NOTIFY selectedChanged)
    Q_PROPERTY(QVariantMap details READ details NOTIFY detailsChanged)
    /// What's waiting in the "add" sheet: [{input, kind: magnet|file|url, name, size,
    /// size_guess, files: [{path, size, index}], file_count, files_complete, priorities (one per
    /// file), hash, magnet, meta: ready|fetching|failed, meta_error, since, seeds, leechers,
    /// source, category, private, ok, error}]. Every torrent is added by its magnet link: a
    /// .torrent's is made from its info hash, a link's comes from the engine (fetchMetadata),
    /// and a magnet's files come from peers before it is added.
    Q_PROPERTY(QVariantList pending READ pending NOTIFY pendingChanged)
    /// How private torrenting is right now: {required, interface, up, bound, protected,
    /// encryption, anonymous, blocklist: {on, loaded, updated, updating, error}}.
    Q_PROPERTY(QVariantMap protection READ protection NOTIFY protectionChanged)
    /// "Check my torrent address": {} before the first check, {busy: true} during one, then
    /// {level, title, detail, torrent, torrent6, ordinary} (address.h).
    Q_PROPERTY(QVariantMap address READ address NOTIFY addressChanged)
    /// uQbit has an icon in the tray: closing or minimising the window can hide it there.
    Q_PROPERTY(bool trayShown READ trayShown NOTIFY trayChanged)
    /// Search through the engine's plugins. searchState: "idle", "running", "done", "error"
    /// or "unavailable" (no Python); results: [{name, url, size, seeds, leechers, site,
    /// engine, page}], best seeded first.
    Q_PROPERTY(QString searchState READ searchState NOTIFY searchChanged)
    Q_PROPERTY(QString searchError READ searchError NOTIFY searchChanged)
    // Its own signal: the list is big, and the window re-sorts it whenever it changes.
    Q_PROPERTY(QVariantList searchResults READ searchResults NOTIFY searchResultsChanged)
    Q_PROPERTY(int searchTotal READ searchTotal NOTIFY searchChanged)
    /// The installed search plugins: [{name, fullName, version, enabled, url, categories}].
    Q_PROPERTY(QVariantList plugins READ plugins NOTIFY pluginsChanged)
    Q_PROPERTY(bool pluginsBusy READ pluginsBusy NOTIFY pluginsChanged)
    /// qBittorrent's own plugins that aren't installed: [{name, title, url, about}].
    Q_PROPERTY(QVariantList officialPlugins READ officialPlugins NOTIFY pluginsChanged)
    /// The engine's categories, by name: [{name, folder}] ("" = a folder named after it).
    Q_PROPERTY(QVariantList categories READ categories NOTIFY categoriesChanged)
    /// The categories uQbit can work out from a torrent (auto_category).
    Q_PROPERTY(QStringList guessable READ guessable CONSTANT)
    /// What scans finished downloads: {kind: oysterav|clamav|"", title}.
    Q_PROPERTY(QVariantMap scanner READ scanner NOTIFY scannerChanged)
    /// What each torrent's scan said, by hash: {verdict, threats, detail, scanner, at, text}.
    Q_PROPERTY(QVariantMap scans READ scans NOTIFY scansChanged)
    /// The tracker lists: {sources: [{id, title, about, on}], count, updated, updating, error}.
    Q_PROPERTY(QVariantMap trackers READ trackers NOTIFY trackersChanged)

public:
    explicit App(const QStringList &initial, QObject *parent = nullptr);
    ~App() override;
    static App *create(QQmlEngine *, QJSEngine *);

    TorrentModel *torrents() { return &m_torrents; }
    uqtheme::Watcher *theme() { return &m_theme; }
    QVariantMap settings() const { return m_settings; }
    QVariantMap defaults() const;
    QString status() const { return m_status; }
    QString statusText() const { return m_statusText; }
    QString engineVersion() const { return m_engineVersion; }
    bool isDefault() const { return m_isDefault; }
    QString version() const { return QStringLiteral(UQBIT_VERSION); }
    QString selected() const { return m_selected; }
    void select(const QString &hash);
    QVariantMap details() const { return m_details; }
    QVariantList pending() const { return m_pending; }
    void setWindow(QQuickWindow *w) { m_window = w; }
    /// Whether the window can be seen: hidden, the engine is asked far less often.
    void setWindowShown(bool shown);
    bool trayShown() const { return m_trayShown; }
    void setTrayShown(bool on)
    {
        if (on != m_trayShown) {
            m_trayShown = on;
            emit trayChanged();
        }
    }
    QVariantMap protection() const { return m_protection; }
    QVariantMap address() const { return m_address; }
    QString searchState() const { return m_searchState; }
    QString searchError() const { return m_searchError; }
    QVariantList searchResults() const { return m_results; }
    int searchTotal() const { return m_searchTotal; }
    QVariantList plugins() const { return m_plugins; }
    bool pluginsBusy() const { return m_pluginsBusy; }
    QVariantList officialPlugins() const;
    QVariantList categories() const { return m_categories; }
    QStringList guessable() const;
    QVariantMap scanner() const { return m_scanner; }
    QVariantMap scans() const { return m_scans; }
    QVariantMap trackers() const;

    /// Magnet links, torrent URLs and .torrent files (paths or file:// URLs): into the add
    /// sheet, or straight to the engine when "ask before adding" is off.
    Q_INVOKABLE void openInputs(const QStringList &inputs);
    /// The magnet links / torrent URLs on the clipboard, through openInputs. Returns how many.
    Q_INVOKABLE int pasteLinks();
    /// Sends what's in the add sheet to `folder` (local path, "~/..." or file:// URL).
    /// options: {top: first in the queue, sequential, firstLast}.
    Q_INVOKABLE void addPending(const QString &folder, bool start, const QVariantMap &options = {});
    /// Sets the priority (0 skip, 1 normal, 6 high, 7 maximum) of some of a waiting torrent's
    /// files, by their index in its files.
    Q_INVOKABLE void setPendingPriority(int index, const QVariantList &files, int priority);
    /// Asks the engine again for a waiting magnet's files (after it gave up).
    Q_INVOKABLE void retryMetadata(int index);
    Q_INVOKABLE void dropPending(int index);
    Q_INVOKABLE void clearPending();
    /// The disk a folder (path, "~/..." or file:// URL) is on, from its nearest existing folder:
    /// {ok, free, total, root}.
    Q_INVOKABLE QVariantMap storage(const QString &folder) const;
    Q_INVOKABLE void setRunning(const QStringList &hashes, bool run);
    Q_INVOKABLE void remove(const QStringList &hashes, bool deleteFiles);
    Q_INVOKABLE void recheck(const QString &hash);
    Q_INVOKABLE void reannounce(const QString &hash);
    Q_INVOKABLE void setFileWanted(int index, bool wanted);
    /// The selected torrent's file `index`: 0 skip, 1 normal, 6 high, 7 maximum.
    Q_INVOKABLE void setFilePriority(int index, int priority);
    /// Moves torrents in the download queue: "top", "up", "down" or "bottom".
    Q_INVOKABLE void moveInQueue(const QStringList &hashes, const QString &where);
    /// Runs torrents whatever the queue's limits say (on), or puts them back in it.
    Q_INVOKABLE void setForceStart(const QStringList &hashes, bool on);
    /// A torrent's own limits: {download, upload (KiB/s, 0 none), ratio, minutes (-2 the
    /// settings' default, -1 none), action (default|stop|remove), forced, queue (0 not queued)}.
    Q_INVOKABLE QVariantMap limitsOf(const QString &hash) const;
    /// Changes some of a torrent's limits (the keys limitsOf gives).
    Q_INVOKABLE void setLimits(const QString &hash, const QVariantMap &limits);
    /// Slow mode: the engine's alternative speed limits (slow_download_limit, ...).
    Q_INVOKABLE void setSlowMode(bool on);
    Q_INVOKABLE void openFolder(const QString &hash);
    Q_INVOKABLE void copyMagnet(const QString &hash);
    Q_INVOKABLE void makeDefault();
    Q_INVOKABLE void retry();
    Q_INVOKABLE void raise();
    Q_INVOKABLE void quit();
    /// A folder (path, "~/..." or file:// URL) shown the way the settings write it ("~/x").
    Q_INVOKABLE QString prettyFolder(const QString &folder) const;
    Q_INVOKABLE QString downloadFolder() const;
    /// Changes one setting (as `uqbit config set` does); returns an error or "".
    Q_INVOKABLE QString setSetting(const QString &key, const QString &value);
    Q_INVOKABLE void updateBlocklist();
    Q_INVOKABLE void checkAddress();
    /// The category of one of the torrents waiting in the add sheet.
    Q_INVOKABLE void setPendingCategory(int index, const QString &category);
    Q_INVOKABLE void setPendingName(int index, const QString &name);
    /// Makes a category or changes its folder ("" = inside the download folder); "" or why not.
    Q_INVOKABLE QString saveCategory(const QString &name, const QString &folder);
    Q_INVOKABLE void removeCategory(const QString &name);
    Q_INVOKABLE void setCategory(const QStringList &hashes, const QString &category);
    /// Scans a torrent's files now (`uqbit scan ID`, on its own).
    Q_INVOKABLE void scanTorrent(const QString &hash);
    /// Looks again for oysterAV / ClamAV (one of them may have just been installed).
    Q_INVOKABLE void findScanner();
    /// Turns one of the named tracker lists on or off.
    Q_INVOKABLE void setTrackerSource(const QString &id, bool on);
    /// Downloads the tracker lists now and brings the torrents in line.
    Q_INVOKABLE void updateTrackers();

    Q_INVOKABLE void search(const QString &pattern, const QString &category, const QString &plugin = {});
    /// A search result's link or name on the clipboard: `what` is "link" or "name".
    Q_INVOKABLE void copyResult(int index, const QString &what);
    Q_INVOKABLE void stopSearch();
    Q_INVOKABLE void clearSearch();
    /// Adds a search result the way a pasted link is added: through the add sheet. A link to a
    /// site's page is turned into the torrent first, by the plugin that found it.
    Q_INVOKABLE void addResult(int index);
    Q_INVOKABLE void openPage(int index);
    Q_INVOKABLE void refreshPlugins();
    /// A plugin's .py URL (https only) or one of officialPlugins' names.
    Q_INVOKABLE void installPlugin(const QString &urlOrName);
    Q_INVOKABLE void uninstallPlugin(const QString &name);
    Q_INVOKABLE void enablePlugin(const QString &name, bool on);
    Q_INVOKABLE void updatePlugins();

signals:
    void settingsChanged();
    void statusChanged();
    void defaultChanged();
    void selectedChanged();
    void detailsChanged();
    void pendingChanged();
    void protectionChanged();
    void searchResultsChanged();
    void addressChanged();
    void trayChanged();
    void searchChanged();
    void pluginsChanged();
    void categoriesChanged();
    void scannerChanged();
    void scansChanged();
    void trackersChanged();
    /// The add sheet should open (pending has something to show).
    void addRequested();
    /// Something to say for a moment (added, removed, failed...).
    void notice(const QString &text);

private:
    void loadSettings();
    void connectEngine();
    void poll();
    void refreshDetails();
    void setStatus(const QString &status, const QString &text);
    void applyPreferences();
    void updateDefault();
    void done(const Reply &r, const QString &failed);
    // protect.cpp
    void checkProtection();
    void setProtection(const QVariantMap &p);
    /// When the sandboxed engine can't write to `folder` yet: lets it, restarts it and runs
    /// `then` once it is back. Returns false when nothing needed doing (run `then` yourself).
    bool makeWritable(const QString &folder, std::function<void()> then);
    void engineReady();
    // search.cpp
    void pollSearch();
    void pluginCall(const QString &path, const QUrlQuery &form, const QString &okText);
    /// Brings in the plugins in qBittorrent's plugin folder (import_plugins).
    void importQbtPlugins();
    // manage.cpp
    void applyCategories(const QJsonObject &maindata);
    void loadScans();
    /// Magnet links added with no category: once their files are known, they get one.
    void categorizeArrived();
    // pending.cpp: the add sheet's torrents: metadata from the engine, and sending them.
    void sendPending(const QString &folder, bool start, const QVariantMap &options);
    /// Fills in what's known (already in the list, trackers from search results); false when
    /// the same torrent is waiting already.
    bool checkPendingItem(QVariantMap &item);
    void fetchPendingMetadata();
    /// Sets the files skip_patterns matches to Skip ({skipped_names: how many}).
    void skipByName(QVariantMap &item) const;
    void applyMetadata(const QString &source, const Reply &r);
    void cancelMetadata(const QVariant &item);
    QTimer m_metaTimer;
    QSet<QString> m_metaAsking;
    QString m_apiVersion;
    // adding.cpp: openInputs with what the caller already knows ({name, size, source, temp});
    // `temp` marks a .torrent uQbit downloaded itself, removed once it is sent or dropped.
    void queueInputs(const QStringList &inputs, const QVariantMap &hint);
    void forgetTemp(const QVariant &item);
    // searchadd.cpp
    void fetchResult(const QVariantMap &result);
    void engineDownload(const QVariantMap &result);
    QVariantList m_categories;
    QVariantMap m_scanner;
    QVariantMap m_scans;
    QStringList m_awaitingCategory;
    QString m_trackersError;
    QTimer m_importTimer;
    bool m_importing = false;
    QTimer m_protectTimer;
    QVariantMap m_protection;
    QVariantMap m_address;
    QString m_bound;            // the engine's current_network_interface, as last seen
    bool m_boundKnown = false;
    bool m_binding = false;
    bool m_blocklistUpdating = false;
    bool m_trackersUpdating = false;
    QDateTime m_trackersTried;
    void refreshTrackers();
    QString m_blocklistError;
    std::function<void()> m_afterReady;
    QTimer m_searchTimer;
    int m_searchId = -1;
    QString m_searchState = QStringLiteral("idle");
    QString m_searchError;
    QVariantList m_results;
    int m_searchTotal = 0;
    QVariantList m_plugins;
    bool m_pluginsBusy = false;
    QStringList m_initial;
    Config m_config;
    QVariantMap m_settings;
    Client *m_client = nullptr;
    TorrentModel m_torrents;
    /// Lists unfinished torrents in hauler and does what is asked there.
    HaulerLink m_hauler{&m_torrents, [this](const QString &hash, const QString &action) {
        if (m_client)
            m_client->startStop({hash}, action == "resume", [](const Reply &) {});
    }};
    uqtheme::Watcher m_theme{tokensPath()};
    QFileSystemWatcher m_configWatch;
    QFileSystemWatcher m_stateWatch;
    QTimer m_poll;
    QTimer m_detailsTimer;
    QPointer<QQuickWindow> m_window;
    QString m_status = QStringLiteral("starting");
    QString m_statusText;
    QString m_engineVersion;
    QString m_selected;
    QVariantMap m_details;
    QVariantList m_pending;
    qint64 m_rid = 0;
    int m_tries = 0;
    bool m_polling = false;
    bool m_windowShown = true;
    int m_detailsTick = 0;
    bool m_startedEngine = false;
    bool m_isDefault = false;
    bool m_trayShown = false;
};

} // namespace uqbit
