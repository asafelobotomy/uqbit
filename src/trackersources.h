// The public tracker lists uQbit knows by name (`tracker_sources`); any other list goes in
// `tracker_lists` by its link. All are plain text, one announce URL per line, rebuilt at least
// daily by their projects.
#pragma once

#include <QList>
#include <QString>

namespace uqbit {

struct TrackerSource {
    const char *id;
    const char *title;
    const char *about;
    const char *url;
};

inline const QList<TrackerSource> &trackerSources()
{
    static const QList<TrackerSource> all = {
        {"ngosang-best", "ngosang: best", "The 20 best public trackers, tested daily. The usual choice.",
         "https://raw.githubusercontent.com/ngosang/trackerslist/master/trackers_best.txt"},
        {"ngosang-all", "ngosang: all", "Every working tracker ngosang knows (about 80).",
         "https://raw.githubusercontent.com/ngosang/trackerslist/master/trackers_all.txt"},
        {"ngosang-https", "ngosang: HTTPS only", "Only trackers reached over an encrypted connection (about 15).",
         "https://raw.githubusercontent.com/ngosang/trackerslist/master/trackers_all_https.txt"},
        {"ngosang-ip", "ngosang: best, by address", "The best list as IP addresses, for when tracker names are blocked.",
         "https://raw.githubusercontent.com/ngosang/trackerslist/master/trackers_best_ip.txt"},
        {"xiu2-best", "XIU2: best", "XIU2's TrackersListCollection, its best picks (about 75).",
         "https://raw.githubusercontent.com/XIU2/TrackersListCollection/master/best.txt"},
        {"xiu2-all", "XIU2: all", "Everything in XIU2's collection (about 130).",
         "https://raw.githubusercontent.com/XIU2/TrackersListCollection/master/all.txt"},
        {"newtrackon-stable", "newTrackon: stable", "Trackers newTrackon has seen up 95% of the time (about 55).",
         "https://newtrackon.com/api/stable"},
        {"adysec-best", "adysec: best", "adysec's daily-tested list, a large one (about 300).",
         "https://raw.githubusercontent.com/adysec/tracker/main/trackers_best.txt"},
    };
    return all;
}

inline const TrackerSource *findTrackerSource(const QString &id)
{
    for (const TrackerSource &s : trackerSources())
        if (id == QLatin1String(s.id))
            return &s;
    return nullptr;
}

} // namespace uqbit
