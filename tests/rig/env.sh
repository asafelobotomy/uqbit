# Source after up.sh: the rig's environment, plus shot FILE, click X Y [WAIT], restart [ARGS],
# api PATH [curl args] (uQbit's engine) and clean (removes every torrent and download).
R=${RIG:-/rig}; B=${BUILD:-/tmp/build}
unset http_proxy https_proxy HTTP_PROXY HTTPS_PROXY
export HOME=$R/home XDG_CONFIG_HOME=$R/home/.config XDG_STATE_HOME=$R/home/.local/state XDG_DATA_HOME=$R/home/.local/share
export UQBIT_NO_SYSTEMD=1 LANG=C.UTF-8 DISPLAY=:95 QT_QPA_PLATFORM=xcb
. $R/dbus.env
shot() { import -window root "$1"; }
click() { xdotool mousemove $1 $2 click 1; sleep ${3:-0.6}; }
restart() { pkill -x uqbit; sleep 1; $B/uqbit "$@" >$R/uqbit.log 2>&1 & sleep 3; W=$(xdotool search --name "^uQbit" | head -1); xdotool windowsize $W 1280 900 windowmove $W 0 0; sleep 1; }
api() { curl -s -c /tmp/c -d "username=uqbit&password=$(cat $XDG_STATE_HOME/uqbit/webui-password)" http://127.0.0.1:17999/api/v2/auth/login >/dev/null; p=$1; shift; curl -s -b /tmp/c "$@" "http://127.0.0.1:17999/api/v2/$p"; }
clean() { api torrents/delete -d hashes=all -d deleteFiles=true; rm -rf $HOME/Downloads/*; }
