#!/bin/sh
# Runs the engine's systemd user unit (packaging/systemd/uqbit-engine.service) as it ships, with
# its sandbox, under a real user manager, and checks the sandbox does what the unit says:
#   - the engine starts and answers on 127.0.0.1;
#   - it writes its profile and the download folder (a path with a space, as uQbit's
#     folders.conf drop-in quotes it), and sees nothing else of the home folder;
#   - Python's multiprocessing (search plugins) works inside it;
#   - it has no way out: no session bus and no systemd socket, so what it runs can't start a
#     unit outside the sandbox, and it can read uQbit's records but not change them;
#   - a note left in <state>/finished (what `uqbit finished` does) has uqbit-finished.path
#     start uqbit-finished.service outside the sandbox (the notification and the virus scan).
# uqbit itself isn't needed: a drop-in runs qbittorrent-nox directly with a profile written here.
# Needs: systemd --user (lingering), qbittorrent-nox, python3, curl. CI: the "sandbox" job.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
unit="$here/../../packaging/systemd/uqbit-engine.service"
cfg="$HOME/.config/systemd/user"
profile="$HOME/.local/share/uqbit"
state="$HOME/.local/state/uqbit"
dl="$HOME/My Downloads"
# A colon splits a BindPaths line in two unless it is written "\:" (sandboxDropIn does).
colon="$HOME/Show: Season 1"
port=17846

fail() { echo "FAIL: $*"; systemctl --user status uqbit-engine --no-pager || true;
         journalctl --user -u uqbit-engine --no-pager | tail -40 || true; exit 1; }

mkdir -p "$cfg/uqbit-engine.service.d" "$profile/qBittorrent/config" "$state" "$dl" "$colon"
rm -f "$colon/.written"
echo secret > "$HOME/.uqbit-secret"
rm -f "$dl"/.leak "$dl"/.home "$HOME/.forbidden" "$HOME/.uqbit-scan-probe" "$dl"/.written "$dl"/.python
rm -f "$HOME/.uqbit-escaped" "$dl"/.records "$state/tampered"
rm -rf "$state/finished"
echo "$dl" > "$state/folders"
cp "$unit" "$cfg/uqbit-engine.service"
cp "$here/../../packaging/systemd/uqbit-finished.path" "$here/../../packaging/systemd/uqbit-finished.service" "$cfg/"
mkdir -p "$cfg/uqbit-finished.service.d"
# For the test only: what the service would do with the notes, without uqbit.
cat > "$cfg/uqbit-finished.service.d/test.conf" <<CONF
[Service]
ExecStart=
ExecStart=/bin/sh -c 'cat "$state"/finished/*.json > "$HOME/.uqbit-scan-probe"; rm -f "$state"/finished/*.json'
CONF
# The port forwarder beside the engine; for the test only: a stand-in for `uqbit forward run`.
cp "$here/../../packaging/systemd/uqbit-forward.service" "$cfg/"
mkdir -p "$cfg/uqbit-forward.service.d"
rm -f "$state/forward.json" "$HOME/.uqbit-forward-wrote"
cat > "$cfg/uqbit-forward.service.d/test.conf" <<CONF
[Service]
ExecStart=
ExecStart=/bin/sh -c 'echo "{}" > "$state/forward.json"; touch "$HOME/.uqbit-forward-wrote" 2>/dev/null; exec sleep 600'
CONF
# What uQbit writes (src/engine.cpp, sandboxDropIn).
cat > "$cfg/uqbit-engine.service.d/folders.conf" <<CONF
[Service]
ReadWritePaths="-$profile"
BindReadOnlyPaths="-$state"
ReadWritePaths="-$state/finished"
ReadWritePaths="-$dl"
ReadWritePaths="-$HOME/Not There"
ReadWritePaths="-$colon"
BindPaths="-$profile"
BindPaths="-$state/finished"
BindPaths="-$dl"
BindPaths="-$HOME/Not There"
BindPaths="-$HOME/Show\\: Season 1"
CONF
# For the test only: the engine without uqbit, then probes run inside the same sandbox.
cat > "$cfg/uqbit-engine.service.d/test.conf" <<CONF
[Service]
ExecStartPre=
ExecStart=
ExecStart=/usr/bin/qbittorrent-nox --profile=$profile --webui-port=$port
ExecStartPost=/bin/sh -c 'touch "$colon/.written"; exit 0'
ExecStartPost=/bin/sh -c 'touch "$dl/.written"; touch "$HOME/.forbidden" 2>/dev/null; touch /etc/uqbit-forbidden 2>/dev/null; exit 0'
ExecStartPost=/bin/sh -c 'cat "$HOME/.uqbit-secret" > "$dl/.leak" 2>/dev/null; ls -A "$HOME" > "$dl/.home"; exit 0'
ExecStartPost=/bin/sh -c 'python3 -c "import multiprocessing as m; q = m.SimpleQueue(); q.put(1); print(q.get())" > "$dl/.python" 2>&1; exit 0'
ExecStartPost=/bin/sh -c 'systemd-run --user --collect --quiet -- /usr/bin/touch "$HOME/.uqbit-escaped"; busctl --user list >/dev/null 2>&1 && touch "$dl/.bus"; exit 0'
ExecStartPost=/bin/sh -c 'cat "$state/folders" > "$dl/.records"; echo /etc >> "$state/folders"; touch "$state/tampered"; exit 0'
ExecStartPost=/bin/sh -c 'echo probe-note > "$state/finished/probe.json"; exit 0'
CONF
cat > "$profile/qBittorrent/config/qBittorrent.conf" <<CONF
[LegalNotice]
Accepted=true

[Preferences]
WebUI\Enabled=true
WebUI\Address=127.0.0.1
WebUI\Port=$port
WebUI\LocalHostAuth=false
CONF

systemctl --user daemon-reload
systemctl --user start uqbit-engine.service || fail "the sandboxed unit starts"
i=0
until curl -sf "http://127.0.0.1:$port/api/v2/app/version" >/dev/null; do
    i=$((i + 1)); [ $i -lt 60 ] || fail "the engine answers"; sleep 0.5
done
echo "engine $(curl -s "http://127.0.0.1:$port/api/v2/app/version") answers inside the sandbox"

[ -f "$dl/.written" ] || fail "the download folder (with a space in its name) is writable"
[ -f "$colon/.written" ] || fail "a folder with a colon in its name is writable"
[ ! -e "$HOME/.forbidden" ] || fail "the rest of the home folder is read-only"
[ ! -e /etc/uqbit-forbidden ] || fail "the system is read-only"
[ ! -s "$dl/.leak" ] || fail "the rest of the home folder can't be read"
! grep -qx '.uqbit-secret' "$dl/.home" || fail "the rest of the home folder isn't there to list"
grep -qx 1 "$dl/.python" || { cat "$dl/.python"; fail "Python multiprocessing works (search plugins)"; }
i=0
until [ -e "$HOME/.uqbit-scan-probe" ]; do
    i=$((i + 1)); [ $i -lt 20 ] || fail "a note left in finished/ starts uqbit-finished.service outside the sandbox"; sleep 0.5
done
grep -q probe "$HOME/.uqbit-scan-probe" || fail "the service outside reads the note"
[ ! -e "$HOME/.uqbit-escaped" ] || fail "nothing inside the sandbox can start a unit outside it"
[ ! -e "$dl/.bus" ] || fail "the session bus isn't there inside the sandbox"
grep -qxF "$dl" "$dl/.records" || fail "uQbit's records can be read inside the sandbox"
[ "$(cat "$state/folders")" = "$dl" ] || fail "uQbit's records can't be changed from inside the sandbox"
[ ! -e "$state/tampered" ] || fail "uQbit's state folder is read-only inside the sandbox"
i=0
until [ -e "$state/forward.json" ]; do
    i=$((i + 1)); [ $i -lt 20 ] || fail "the engine brings the port forwarder up, and it can write uQbit's records"; sleep 0.5
done
[ ! -e "$HOME/.uqbit-forward-wrote" ] || fail "the port forwarder can't write the rest of the home folder"
# The engine wrote its own profile (logs, settings) and nothing outside it.
[ -d "$profile/qBittorrent/data" ] || ls -R "$profile" | head
props=$(systemctl --user show uqbit-engine -p ProtectSystem -p ProtectHome -p NoNewPrivileges -p MemoryHigh -p Restart)
echo "$props"
echo "$props" | grep -q '^ProtectSystem=strict' || fail "ProtectSystem=strict holds"
echo "$props" | grep -q '^Restart=on-failure' || fail "it restarts on failure"

# Auto-restart: a crash brings it back.
pid=$(systemctl --user show -p MainPID --value uqbit-engine)
kill -SEGV "$pid"
sleep 8
[ "$(systemctl --user show -p MainPID --value uqbit-engine)" != "$pid" ] || fail "a crash restarts it"
systemctl --user is-active --quiet uqbit-engine || fail "it is running again after the crash"

systemctl --user is-active --quiet uqbit-forward || fail "the port forwarder is still up after the engine's restart"
systemctl --user stop uqbit-engine
sleep 1
! systemctl --user is-active --quiet uqbit-forward || fail "the port forwarder stops with the engine"
echo "sandbox: all checks passed"
