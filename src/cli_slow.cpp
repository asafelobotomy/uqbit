// `uqbit slow on|off|toggle|status`: slow mode, the engine's alternative speed limits
// (slow_download_limit, slow_upload_limit; slow_schedule turns it on by itself).
#include "cli_util.h"
#include "engine.h"

namespace uqbit {

/// Whether slow mode is on: 1, 0, or -1 when the engine doesn't say.
int slowMode(Client &c)
{
    const Reply r = c.wait([&c](Client::Done d) { c.get("transfer/speedLimitsMode", {}, d); }, 2000);
    if (!r.ok())
        return -1;
    return r.body.trimmed() == "1" ? 1 : 0;
}

int cmdSlow(const QStringList &args, bool asJson, QTextStream &out, QTextStream &err)
{
    const QString sub = args.value(1, QStringLiteral("status"));
    if (args.size() > 2 || !QStringList{"on", "off", "toggle", "status"}.contains(sub))
        return fail(err, "usage: uqbit slow on|off|toggle|status", 2);
    Config cfg;
    Client c(cfg.number("webui_port"), webPassword());
    if (engineVersion(c, 1500).isEmpty())
        return fail(err, "the torrent engine isn't running");
    int now = slowMode(c);
    if (now < 0)
        return fail(err, "the engine didn't say whether slow mode is on");
    const bool want = sub == "on" || (sub == "toggle" && now == 0) || (sub == "status" && now == 1);
    if (sub != "status" && want != (now == 1)) {
        const Reply r = c.wait([&c](Client::Done d) { c.post("transfer/toggleSpeedLimitsMode", {}, d); }, 3000);
        if (!r.ok())
            return fail(err, r.error);
        now = want ? 1 : 0;
    }
    const int down = cfg.number("slow_download_limit");
    const int up = cfg.number("slow_upload_limit");
    if (asJson) {
        json(out, {{"on", now == 1}, {"download_limit", down}, {"upload_limit", up},
                   {"schedule", cfg.boolean("slow_schedule")}, {"from", cfg.text("slow_from")},
                   {"to", cfg.text("slow_to")}, {"days", cfg.text("slow_days")}});
        return 0;
    }
    const auto kib = [](int n) { return n > 0 ? QString::number(n) + " KiB/s" : QStringLiteral("no limit"); };
    out << "slow mode " << (now == 1 ? "on" : "off") << " (down " << kib(down) << ", up " << kib(up) << ")\n";
    if (cfg.boolean("slow_schedule"))
        out << "scheduled " << cfg.text("slow_from") << "-" << cfg.text("slow_to") << ", "
            << cfg.text("slow_days").replace('_', ' ') << '\n';
    return 0;
}

} // namespace uqbit
