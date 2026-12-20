#!/usr/bin/env bash
# Installs a systemd service that runs the Canary server (replaces running it in screen).
#
# Run ON THE SERVER:  sudo bash install-canary-service.sh [server_root] [binary_name]
#   defaults:         server_root=/ots_main  binary_name=canary
#
# Afterwards:
#   sudo systemctl start|stop|restart canary   start / stop (saves the game) / restart
#   sudo systemctl reload canary               SIGHUP: reload config, items, raids, events, core.lua
#   systemctl status canary                    state + last log lines
#   journalctl -u canary -f                    follow the server output live (Ctrl+C to quit)
#   journalctl -u canary -b                    all output since boot
set -euo pipefail

ROOT="${1:-/ots_main}"
ROOT="${ROOT%/}"
BIN_NAME="${2:-canary}"
BIN="$ROOT/$BIN_NAME"
SERVICE=canary
RUN_USER="${SUDO_USER:-ubuntu}"

if [ "$(id -u)" -ne 0 ]; then
	echo "error: run with sudo: sudo bash $0 $*" >&2
	exit 1
fi
if [ ! -x "$BIN" ]; then
	echo "error: $BIN not found or not executable." >&2
	exit 1
fi
if [ "$RUN_USER" = root ]; then
	echo "error: refusing to run the game server as root. Run this with sudo from the server's user account." >&2
	exit 1
fi
RUN_GROUP="$(id -gn "$RUN_USER")"
SYSTEMCTL="$(command -v systemctl)"

echo "==> Writing /etc/systemd/system/$SERVICE.service (user $RUN_USER, root $ROOT)"
cat > "/etc/systemd/system/$SERVICE.service" <<EOF
[Unit]
Description=Canary game server ($BIN)
Wants=network-online.target
After=network-online.target mysql.service mariadb.service

[Service]
Type=simple
User=$RUN_USER
Group=$RUN_GROUP
WorkingDirectory=$ROOT
ExecStart=$BIN
# SIGHUP makes Canary reload config, items, raids, events and core.lua
ExecReload=/bin/kill -HUP \$MAINPID
# SIGTERM makes Canary save and shut down cleanly; give it time before SIGKILL
KillSignal=SIGTERM
KillMode=mixed
TimeoutStopSec=300
# Bring the server back after a crash or an in-game shutdown (like start.sh's loop).
# "systemctl stop" is never undone by this.
Restart=always
RestartSec=5
LimitNOFILE=65536
LimitCORE=infinity
StandardOutput=journal
StandardError=journal
SyslogIdentifier=$SERVICE

[Install]
WantedBy=multi-user.target
EOF

echo "==> Allowing $RUN_USER to control the service without a password"
SUDOERS="/etc/sudoers.d/$SERVICE-service"
cat > "$SUDOERS.tmp" <<EOF
$RUN_USER ALL=(root) NOPASSWD: $SYSTEMCTL start $SERVICE, $SYSTEMCTL stop $SERVICE, $SYSTEMCTL restart $SERVICE, $SYSTEMCTL reload $SERVICE, $SYSTEMCTL status $SERVICE
EOF
chmod 440 "$SUDOERS.tmp"
visudo -cf "$SUDOERS.tmp" >/dev/null
mv -f "$SUDOERS.tmp" "$SUDOERS"

echo "==> Letting $RUN_USER read the service output (journalctl) without sudo"
usermod -aG systemd-journal "$RUN_USER"

# Keep logs across reboots
mkdir -p /var/log/journal
systemctl restart systemd-journald

systemctl daemon-reload
systemctl enable "$SERVICE" >/dev/null
echo "==> Service enabled (starts on boot)."

if pgrep -f "^$BIN( |\$)" >/dev/null || pgrep -x "$BIN_NAME" >/dev/null; then
	echo
	echo "Canary is already running outside the service (screen?). Not starting a second copy."
	echo "Stop it first (in its screen session press Ctrl+C, and stop start.sh's loop if you use it), then:"
	echo "  sudo systemctl start $SERVICE"
else
	systemctl start "$SERVICE"
	echo "==> Started. Follow the output with: journalctl -u $SERVICE -f"
fi
echo "(Log out and back in once so journalctl works without sudo.)"
