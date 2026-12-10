#!/bin/sh
# The add-sheet rig: a real swarm on 127.0.0.1 so magnet links get their files from peers.
# A tracker (tracker.py, :6969), a web server with the .torrent files (:8099), a second
# qbittorrent-nox seeding "Rig Show" (4 files in folders) and "Rig Album" (:18090), a fake search
# plugin (rigplug.py: one magnet result, one page result fetched through the engine), Xvfb :95
# and uqbit. Run as a normal user with the rig at RIG (default /rig; copy tests/rig there) and
# the build at BUILD (default /tmp/build). Then: . $RIG/env.sh; click 600 90; shot /tmp/a.png
set -e
R=${RIG:-/rig}; B=${BUILD:-/tmp/build}
unset http_proxy https_proxy HTTP_PROXY HTTPS_PROXY
export HOME=$R/home XDG_CONFIG_HOME=$R/home/.config XDG_STATE_HOME=$R/home/.local/state XDG_DATA_HOME=$R/home/.local/share
export UQBIT_NO_SYSTEMD=1 LANG=C.UTF-8 DISPLAY=:95 QT_QPA_PLATFORM=xcb QT_FORCE_STDERR_LOGGING=1
mkdir -p $R/data/"Rig Show"/S01 $R/data/"Rig Show"/extras $R/data/"Rig Album" $R/www/page $R/seed/qBittorrent/config $HOME/Downloads
if [ ! -f $R/www/"Rig Album.torrent" ]; then
  head -c 3145728 /dev/urandom > $R/data/"Rig Show"/S01/e01.mkv
  head -c 3670016 /dev/urandom > $R/data/"Rig Show"/S01/e02.mkv
  head -c 524288 /dev/urandom > $R/data/"Rig Show"/extras/sample.mkv
  echo "read me" > $R/data/"Rig Show"/readme.txt
  head -c 1048576 /dev/urandom > $R/data/"Rig Album"/01.flac
  head -c 1048576 /dev/urandom > $R/data/"Rig Album"/02.flac
  head -c 20000 /dev/urandom > $R/data/"Rig Album"/cover.jpg
  sh_hash=$(python3 $R/mk.py $R/www/"Rig Show.torrent" $R/data/"Rig Show" http://127.0.0.1:6969/announce)
  python3 $R/mk.py $R/www/"Rig Album.torrent" $R/data/"Rig Album" http://127.0.0.1:6969/announce > $R/album.hash
  echo "magnet:?xt=urn:btih:$sh_hash&dn=Rig+Show&tr=http%3A%2F%2F127.0.0.1%3A6969%2Fannounce" > $R/magnet.txt
  echo "$sh_hash" > $R/show.hash
fi
python3 $R/tracker.py & echo $! > $R/pids
(cd $R/www && python3 -m http.server 8099 --bind 127.0.0.1 >/dev/null 2>&1) & echo $! >> $R/pids
cat > $R/seed/qBittorrent/config/qBittorrent.conf <<C
[BitTorrent]
Session\Port=46001
Session\QueueingSystemEnabled=false
[Preferences]
WebUI\Port=18090
WebUI\LocalHostAuth=false
WebUI\Address=127.0.0.1
[LegalNotice]
Accepted=true
C
qbittorrent-nox --profile=$R/seed >$R/seed.log 2>&1 & echo $! >> $R/pids
sleep 3
for t in "Rig Show" "Rig Album"; do
  curl -s -F "torrents=@$R/www/$t.torrent" -F savepath=$R/data -F stopped=false http://127.0.0.1:18090/api/v2/torrents/add; echo
done
$B/uqbit config set webui_port 17999 >/dev/null
$B/uqbit config set blocklist false >/dev/null
$B/uqbit config set tracker_sources "" >/dev/null
$B/uqbit config set ask_before_adding true >/dev/null
$B/uqbit config set scan_downloads false >/dev/null
E=$XDG_DATA_HOME/uqbit/qBittorrent/data/nova3/engines; mkdir -p "$E"; cp $R/rigplug.py "$E/"
Xvfb :95 -screen 0 1280x900x24 >/dev/null 2>&1 & echo $! >> $R/pids
sleep 1
dbus-launch --sh-syntax > $R/dbus.env
. $R/dbus.env
$B/uqbit >$R/uqbit.log 2>&1 & echo $! >> $R/pids
echo up
