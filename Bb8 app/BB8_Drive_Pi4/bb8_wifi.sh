#!/usr/bin/env bash
# Switch the Pi between "BB-8 hotspot" and your normal WiFi / Ethernet.
#   bash bb8_wifi.sh off     hotspot OFF now and at every boot (Pi can join your home WiFi, get updates)
#   bash bb8_wifi.sh on      hotspot ON now and at every boot  (robot mode)
# Careful: "on" and "off" cut a WiFi SSH session. Use Ethernet, or just reboot afterwards.
set -euo pipefail
CON=BB8-Hotspot
case "${1:-}" in
  off) sudo nmcli connection modify "$CON" connection.autoconnect no; sudo nmcli connection down "$CON" || true
       echo "Hotspot is OFF (also after reboot). Join your home WiFi with: sudo nmtui   (Activate a connection)";;
  on)  sudo nmcli connection modify "$CON" connection.autoconnect yes; sudo nmcli connection up "$CON"
       echo "Hotspot is ON: join the BB-8 WiFi and open http://192.168.4.1";;
  *)   echo "Usage: bash bb8_wifi.sh on|off"; exit 1;;
esac
