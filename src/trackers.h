// Tracker lists: public lists of trackers (ngosang/trackerslist and the like) that uQbit adds to
// public torrents, so they find more peers. Named sources (`tracker_sources`, see
// trackersources.h) and any number of other list URLs (`tracker_lists`, space-separated); uQbit downloads them itself, merges them and hands the engine one list
// (`add_trackers`), so it works with every engine version. The engine never adds them to
// private torrents.
#pragma once

#include <QJsonArray>
#include <QString>
#include <QStringList>

#include <functional>

namespace uqbit {

class Client;
class Config;

/// The list URLs: the named sources (`tracker_sources`) and then the links in
/// `tracker_lists`, in order, without repeats.
QStringList trackerListUrls(const Config &config);
/// The tracker URLs in a downloaded list (one per line, blank lines between tiers; "#"
/// comments), keeping only udp://, http://, https:// and wss:// announce URLs.
QStringList parseTrackers(const QByteArray &list);
/// The merged list uQbit keeps (<state>/trackers.txt); empty when there is none yet.
QStringList storedTrackers();
QString trackersPath();
/// Saves the merged list; false when it can't.
bool storeTrackers(const QStringList &trackers);
/// No list yet, or it's a day old.
bool trackersStale();
/// Downloads every list, merges and stores them and, with `apply`, has the running engine use
/// them (else it gets them when it starts). `done` gets "" or what went wrong (a list that
/// fails is skipped while another one works) and how many trackers there are now.
void updateTrackerLists(Client *client, const Config &config, bool apply,
                        std::function<void(const QString &error, int count)> done);

/// The list as the engine takes it: every tracker in a tier of its own (a blank line between
/// them), so a torrent announces to all of them and not only to the first that answers.
QString trackerTiers(const QStringList &trackers);
/// Brings the torrents already in the engine in line with the list (`trackers_existing`):
/// every public torrent gets the trackers of `now` it lacks, and loses those that were in
/// `before` but have left the lists, unless that tracker is working for it. Private torrents
/// are never touched. `done` gets "" or an error, and how many torrents changed.
void syncTorrentTrackers(Client *client, const QStringList &before, const QStringList &now,
                         std::function<void(const QString &error, int changed)> done);
/// What a torrent should gain and lose: `present` is its torrents/trackers answer.
struct TrackerChange {
    QStringList add;
    QStringList remove;
};
TrackerChange trackerChange(const QJsonArray &present, const QStringList &before,
                            const QStringList &now);

} // namespace uqbit
