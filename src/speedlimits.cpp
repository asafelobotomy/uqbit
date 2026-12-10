#include "speedlimits.h"

#include <QRegularExpression>

namespace uqbit {

QStringList slowDayChoices()
{
    return {QStringLiteral("every_day"), QStringLiteral("weekdays"), QStringLiteral("weekends"),
            QStringLiteral("monday"),    QStringLiteral("tuesday"),  QStringLiteral("wednesday"),
            QStringLiteral("thursday"),  QStringLiteral("friday"),   QStringLiteral("saturday"),
            QStringLiteral("sunday")};
}

QStringList skipPatterns(const Config &config)
{
    QStringList out;
    if (!config.boolean("skip_files"))
        return out;
    for (const QString &p : config.text("skip_patterns").split(',', Qt::SkipEmptyParts)) {
        const QString t = p.trimmed();
        if (!t.isEmpty() && !out.contains(t))
            out << t;
    }
    return out;
}

bool skippedByName(const QString &path, const QStringList &patterns)
{
    if (patterns.isEmpty())
        return false;
    const QStringList parts = path.split('/', Qt::SkipEmptyParts);
    for (const QString &p : patterns) {
        // Anchored: the pattern has to match the whole name, as the engine's filter does.
        const QRegularExpression whole(QRegularExpression::wildcardToRegularExpression(p),
                                       QRegularExpression::CaseInsensitiveOption);
        if (!whole.isValid())
            continue;
        for (const QString &part : parts)
            if (whole.match(part).hasMatch())
                return true;
    }
    return false;
}

static int minutesOf(const QString &clock)
{
    return clock.left(2).toInt() * 60 + clock.mid(3, 2).toInt();
}

void addSpeedPrefs(QJsonObject &prefs, const Config &config)
{
    // The engine counts these in bytes/s; 0 is "no limit" in both.
    prefs.insert("alt_dl_limit", config.number("slow_download_limit") * 1024);
    prefs.insert("alt_up_limit", config.number("slow_upload_limit") * 1024);
    prefs.insert("scheduler_enabled", config.boolean("slow_schedule"));
    const int from = minutesOf(config.text("slow_from"));
    const int to = minutesOf(config.text("slow_to"));
    prefs.insert("schedule_from_hour", from / 60);
    prefs.insert("schedule_from_min", from % 60);
    prefs.insert("schedule_to_hour", to / 60);
    prefs.insert("schedule_to_min", to % 60);
    prefs.insert("scheduler_days", std::max(0, int(slowDayChoices().indexOf(config.text("slow_days")))));
    const QStringList skip = skipPatterns(config);
    prefs.insert("excluded_file_names_enabled", !skip.isEmpty());
    prefs.insert("excluded_file_names", skip.join('\n'));
}

QUrlQuery shareLimitsForm(const QString &hash, const QVariantMap &limits, int inactive)
{
    const double ratio = limits.value("ratio", -2).toDouble();
    const int minutes = limits.value("minutes", -2).toInt();
    QUrlQuery form;
    form.addQueryItem("hashes", hash);
    form.addQueryItem("ratioLimit", ratio >= 0 ? QString::number(ratio, 'f', 2)
                                               : QString::number(ratio < -1.5 ? -2 : -1));
    form.addQueryItem("seedingTimeLimit", QString::number(minutes >= 0 ? minutes : minutes < -1 ? -2 : -1));
    form.addQueryItem("inactiveSeedingTimeLimit", QString::number(inactive));
    // qBittorrent 5.2+ wants both of these, and older engines ignore them.
    const QString action = limits.value("action").toString();
    form.addQueryItem("shareLimitAction", action == "stop" ? "Stop" : action == "remove" ? "Remove" : "Default");
    const QString mode = limits.value("mode").toString();
    form.addQueryItem("shareLimitsMode", mode.isEmpty() ? QStringLiteral("Default") : mode);
    return form;
}

QVariantMap torrentLimits(const QVariantMap &t)
{
    // -1 and 0 both mean "none" for the speed limits.
    const auto kib = [&](const char *key) { return std::max<qint64>(0, t.value(key).toLongLong()) / 1024; };
    const QString action = t.value("share_limit_action").toString();
    return {{"download", kib("dl_limit")},
            {"upload", kib("up_limit")},
            {"ratio", t.value("ratio_limit", -2).toDouble()},
            {"minutes", t.value("seeding_time_limit", -2).toInt()},
            {"inactive", t.value("inactive_seeding_time_limit", -2).toInt()},
            {"action", action == "Stop" ? "stop" : action == "Remove" ? "remove" : "default"},
            // Whether one limit or all of them end seeding (kept as the engine has it).
            {"mode", t.value("share_limits_mode", QStringLiteral("Default")).toString()},
            {"forced", t.value("force_start").toBool()},
            {"queue", t.value("queue_rank", t.value("priority")).toInt()}};
}

} // namespace uqbit
