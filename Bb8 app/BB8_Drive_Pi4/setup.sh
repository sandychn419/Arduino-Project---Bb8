#!/usr/bin/env bash
# BB-8 Drive for Raspberry Pi 4 - one-command setup.
#   Run it from inside this folder, while the Pi is on Ethernet or your home WiFi (it needs internet once):
#       bash setup.sh
# It: installs the helper packages, copies the program to /opt/bb8, makes the Pi's own WiFi hotspot
# (name + password come from config.h), and starts the program automatically at every boot.
# It does NOT turn the hotspot on right now (that would cut your SSH session). Reboot at the end.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RUN_USER="${SUDO_USER:-$USER}"
INSTALL_DIR=/opt/bb8
CON_NAME=BB8-Hotspot
WIFI_IF="${WIFI_IF:-wlan0}"
WIFI_COUNTRY="${WIFI_COUNTRY:-US}"

say()  { printf '\n\033[1;36m== %s\033[0m\n' "$*"; }
die()  { printf '\n\033[1;31mERROR: %s\033[0m\n' "$*" >&2; exit 1; }

[ "$(id -u)" -ne 0 ] || [ -n "${SUDO_USER:-}" ] || die "Run this as your normal user: bash setup.sh   (not as root, not logged in as root)."
for f in bb8_drive.py pi_config.py config.h web_ui.h test_bb8_drive.py; do
  [ -f "$HERE/$f" ] || die "Missing file $f in $HERE - copy the whole BB8_Drive_Pi4 folder to the Pi."
done
command -v sudo >/dev/null || die "sudo not found."
sudo -v || die "Could not get administrator rights (sudo)."

say "1/7  Installing packages (needs internet)"
sudo apt-get update
sudo apt-get install -y python3 python3-gpiozero python3-lgpio network-manager dnsmasq-base rfkill

say "2/7  Checking NetworkManager (Raspberry Pi OS Bookworm uses it by default)"
if ! systemctl is-active --quiet NetworkManager; then
  die "NetworkManager is not running. This setup needs Raspberry Pi OS Bookworm (64-bit or 32-bit). Re-flash the SD card with Raspberry Pi Imager and choose 'Raspberry Pi OS (64-bit)'."
fi
nmcli -t -f DEVICE,TYPE device | grep -q "^${WIFI_IF}:wifi" || die "No WiFi device called ${WIFI_IF} found (nmcli device)."

say "3/7  Self-test of the drive program (fake pins, no motors needed)"
( cd "$HERE" && PYTHONDONTWRITEBYTECODE=1 python3 test_bb8_drive.py | tail -n 4 ) || die "The self-test failed. Do not continue; send the messages above to whoever is helping you."

say "4/7  Installing the program to ${INSTALL_DIR}"
sudo mkdir -p "$INSTALL_DIR"
sudo cp "$HERE/bb8_drive.py" "$HERE/pi_config.py" "$HERE/config.h" "$HERE/web_ui.h" "$INSTALL_DIR/"
sudo chown -R "$RUN_USER":"$RUN_USER" "$INSTALL_DIR"
sudo chmod 640 "$INSTALL_DIR/config.h"          # holds the WiFi password

say "5/7  Making the BB-8 WiFi hotspot (${CON_NAME}, address 192.168.4.1)"
# WiFi needs a country code or it stays switched off
CUR_COUNTRY="$(sudo raspi-config nonint get_wifi_country 2>/dev/null || true)"
if [ -z "$CUR_COUNTRY" ]; then
  echo "Setting WiFi country to ${WIFI_COUNTRY} (change it with: WIFI_COUNTRY=GB bash setup.sh)"
  sudo raspi-config nonint do_wifi_country "$WIFI_COUNTRY" || true
fi
sudo rfkill unblock wifi || true
# name + password come from config.h (the password is never printed)
SSID="$(cd "$HERE" && python3 -c 'import pi_config as c; print(c.load_config()["AP_SSID"])')"
CHAN="$(cd "$HERE" && python3 -c 'import pi_config as c; print(c.load_config()["AP_CHANNEL"])')"
PSK="$(cd "$HERE" && python3 -c 'import pi_config as c; print(c.load_config()["AP_PASSWORD"])')"
[ "${#PSK}" -ge 8 ] && [ "${#PSK}" -le 63 ] || die "AP_PASSWORD in config.h must be 8-63 characters."
sudo nmcli connection delete "$CON_NAME" >/dev/null 2>&1 || true
sudo nmcli connection add type wifi ifname "$WIFI_IF" con-name "$CON_NAME" autoconnect yes ssid "$SSID" \
  802-11-wireless.mode ap 802-11-wireless.band bg 802-11-wireless.channel "$CHAN" 802-11-wireless.powersave 2 \
  wifi-sec.key-mgmt wpa-psk wifi-sec.proto rsn wifi-sec.pairwise ccmp wifi-sec.group ccmp wifi-sec.psk "$PSK" \
  ipv4.method shared ipv4.addresses 192.168.4.1/24 ipv6.method disabled \
  connection.autoconnect-priority 100 >/dev/null
unset PSK
echo "Hotspot '${SSID}' saved. It starts by itself at every boot."

say "6/7  Installing the boot service (bb8-drive)"
sudo tee /etc/systemd/system/bb8-drive.service >/dev/null <<UNIT
[Unit]
Description=BB-8 Drive (web page + motor control)
After=network.target

[Service]
User=${RUN_USER}
SupplementaryGroups=gpio
WorkingDirectory=${INSTALL_DIR}
Environment=LG_WD=/tmp
Environment=PYTHONDONTWRITEBYTECODE=1
ExecStart=/usr/bin/python3 ${INSTALL_DIR}/bb8_drive.py
Restart=always
RestartSec=2
KillSignal=SIGTERM
AmbientCapabilities=CAP_NET_BIND_SERVICE
CapabilityBoundingSet=CAP_NET_BIND_SERVICE
NoNewPrivileges=true

[Install]
WantedBy=multi-user.target
UNIT
sudo systemctl daemon-reload
sudo systemctl enable bb8-drive.service
sudo systemctl restart bb8-drive.service

say "7/7  Checking the service"
sleep 2
if systemctl is-active --quiet bb8-drive.service; then
  echo "bb8-drive is running."
  curl -s --max-time 3 http://127.0.0.1/status && echo
else
  sudo journalctl -u bb8-drive.service -n 20 --no-pager || true
  die "The bb8-drive service did not start (messages above)."
fi

cat <<DONE

==========================================================================
 DONE.  Now reboot:   sudo reboot
 After the reboot the Pi makes the WiFi network '${SSID}' (password = the one in config.h).
 Join it with your phone, then open  http://192.168.4.1  (Add to Home Screen for the app).
 NOTE: while the hotspot is on, the Pi has no internet. For updates use Ethernet,
       or run:  bash bb8_wifi.sh off   (see README.txt).
==========================================================================
DONE
