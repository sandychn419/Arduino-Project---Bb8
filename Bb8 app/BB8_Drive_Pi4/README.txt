BB-8 DRIVE ON A RASPBERRY PI 4                                   (Dec 3, 2026)
=====================================================================================
This folder replaces the Arduino UNO R4 WiFi. The Pi does the same job:
  * makes the same WiFi network (name + password come from config.h - nothing to retype),
  * serves the same web page / phone app at http://192.168.4.1,
  * drives the L298N with the same mixing, speed limit, smooth ramps and the
    "stop if the phone goes quiet for 0.4 s" safety,
  * answers /status for the head, so the head (XIAO) keeps working with NO changes.
The Arduino code in the "BB8_Drive" folder is untouched.
Not ported: the LED matrix (the Pi has none) and "home WiFi" mode (the Pi is always the hotspot).

WHAT YOU NEED
  - Raspberry Pi 4 (any RAM size), microSD card 16 GB or bigger, and a laptop to set it up
  - 5 V / 3 A power for the Pi (see "POWER" below - NOT the 9 V battery, NOT the L298N 5V pin)
  - 6 female-to-female jumper wires (Pi header -> L298N input pins) + 1 more wire for GND
  - the 9 V battery you already use for the motors

-------------------------------------------------------------------------------------
STEP 1  PUT THE OPERATING SYSTEM ON THE SD CARD (on your laptop)
-------------------------------------------------------------------------------------
 1. Download "Raspberry Pi Imager" from raspberrypi.com/software and open it.
 2. Choose device: Raspberry Pi 4.   Choose OS: "Raspberry Pi OS (64-bit)"  (Bookworm, the default one).
    Choose storage: your SD card.
 3. Click NEXT, then "EDIT SETTINGS" (the OS customisation box):
      - Hostname: bb8
      - Username: bb8   Password: pick one and write it down
      - Wi-Fi: type your HOME WiFi name + password, set the WiFi country (for example US)
      - Services tab: tick "Enable SSH", "Use password authentication"
    Save, then YES to apply, then YES to erase and write. Wait until it says done.
 4. Put the card in the Pi, plug in the USB-C power (wall charger or the power bank). Wait 1-2 minutes.

-------------------------------------------------------------------------------------
STEP 2  COPY THESE FILES TO THE PI (laptop and Pi on the same home WiFi)
-------------------------------------------------------------------------------------
Open Terminal on your Mac and type (one line; the quotes matter):
   scp -r "/Users/sandeep/Desktop/Engineering-Scrap/EDD Folder/Arduino Project - Bb8/Bb8 app/BB8_Drive_Pi4" bb8@bb8.local:~/
Type "yes" if it asks about the fingerprint, then the Pi password.
(If bb8.local is not found, look up the Pi's IP address in your router's device list and use bb8@THAT.IP.ADDRESS instead.)

-------------------------------------------------------------------------------------
STEP 3  RUN THE ONE-COMMAND SETUP
-------------------------------------------------------------------------------------
   ssh bb8@bb8.local
   cd BB8_Drive_Pi4
   bash setup.sh
It asks for the Pi password once (sudo), installs what it needs, tests the program with fake pins,
creates the BB-8 WiFi hotspot, and sets the program to start by itself at every boot.
When it says DONE:   sudo shutdown now      (wait for the green light to stop blinking, then unplug power)

-------------------------------------------------------------------------------------
STEP 4  WIRE IT  (everything unplugged!)       see the picture:  BB8_Pi4_Wiring.png
-------------------------------------------------------------------------------------
 Pi header pin (GPIO)   ->  L298N                       what it does
 ---------------------      -------------------------   --------------------------
 pin 32  (GPIO12)       ->  ENA                         right motor speed (PWM)
 pin 29  (GPIO5)        ->  IN1                         right motor direction
 pin 31  (GPIO6)        ->  IN2                         right motor direction
 pin 33  (GPIO13)       ->  ENB                         left motor speed (PWM)
 pin 35  (GPIO19)       ->  IN3                         left motor direction
 pin 37  (GPIO26)       ->  IN4                         left motor direction
 pin 39  (GND)          ->  GND screw terminal          common ground (very important)
 9 V battery +          ->  12V screw terminal
 9 V battery -          ->  GND screw terminal (same one as the Pi GND wire)
 right motor            ->  OUT1 / OUT2
 left motor             ->  OUT3 / OUT4
 Pi power               ->  USB-C port of the Pi, from the power bank (nothing else powers the Pi)

 Pin numbers are positions on the 40-pin header: the pin nearest the SD-card end on the INNER row is
 pin 1, the OUTER row (nearest the board edge) holds the even numbers 2, 4, 6 ... 40.
 For the GND pin: cut one jumper wire in half, strip the end and screw it into the GND terminal
 together with the battery minus wire.

 MUST DO:
  * Pull the two jumper caps off ENA and ENB. (If they stay on, the motors run at full speed only.)
  * Keep the "5V-EN" jumper ON.
  * NEVER connect the L298N "5V" pin to the Pi. The Pi gets power from its USB-C port only.
  * You only need ONE 9 V battery now (motors). The second PP3 that fed the Arduino is not needed.
  * Optional, extra safe: a 10 k resistor from ENA to GND and from ENB to GND keeps the motors off even
    if the program crashes (the Pi already holds these pins low by default).

-------------------------------------------------------------------------------------
STEP 5  USE IT
-------------------------------------------------------------------------------------
 1. Put the robot on a stand so the wheels are free. Power the Pi. Wait about 40 seconds.
 2. On your phone join the WiFi called  BB8-Drive  (password as in config.h).
    The phone may say "no internet" - that is normal, stay connected.
 3. Open  http://192.168.4.1  in the phone browser. Add to Home Screen to make it an app.
 4. Push forward: BOTH wheels must turn forward. If one wheel is backwards, open config.h and set
    INVERT_RIGHT or INVERT_LEFT to true (then see "Changing settings" below).
 5. Turn the phone off or leave the page: the wheels must stop within half a second.
 ALWAYS shut the Pi down before cutting its power:   ssh bb8@192.168.4.1   (while on the BB8-Drive WiFi),
 then  sudo shutdown now.   (Pulling power without this can corrupt the SD card over time.)

 Changing settings (password, wheel direction, speed feel):
   edit config.h in this folder, copy it to the Pi again (scp) and run  bash setup.sh  again.
   Quick way for wheel direction only:  sudo nano /opt/bb8/config.h   then   sudo systemctl restart bb8-drive

-------------------------------------------------------------------------------------
POWER  (the big difference from the Arduino)
-------------------------------------------------------------------------------------
 A Pi 4 needs a steady 5 V at up to 3 A. It uses about 0.6-0.9 A (3-4.5 W) while running the hotspot.
 A 9 V PP3 battery cannot run it (the small 5 V converter on the L298N board cannot either, and the Pi
 would reboot every time the motors start). Simplest working option: a small USB-C power bank that can
 deliver 5 V / 3 A, plugged into the Pi with a USB-C to USB-C cable.
   Recommended: Anker Nano Power Bank A1653 (5000 mAh, 5 V 3 A, 77 x 36.8 x 25 mm, about 100 g)
   https://www.anker.com/products/a1653-usb-c-portable-charger-5000mah
   (also fine: Pimoroni NanoWave 3 5000 mAh, 76 x 27 x 35 mm, 101 g, sold under other names now)
 Expect roughly 5-6 hours on a 5000 mAh bank. The motors keep their own 9 V battery.
 Some banks switch OFF when the current is low. The Pi never draws that little, but if the Pi ever
 shuts down on its own, press the bank's button again.
 Check the power is healthy:   vcgencmd get_throttled     -> should print throttled=0x0
 (anything else, or a lightning-bolt/"under-voltage" message, means the bank or cable is too weak).

 FIT IN THE ROBOT (checked against the 3D model of the chassis, see the report that came with this folder):
  * The Pi 4 (85 x 56 mm) fits on the Deck where the UNO was, long side across the robot. Its holes
    (58 x 49 mm, M2.5) do NOT match the UNO's M3 holes, so it needs a small printed mounting plate.
  * The Battery Tray (two PP3 pockets) is too small for any power bank. The bank needs a new low holder.
  * Not yet designed/printed - this folder only contains the software and wiring.

-------------------------------------------------------------------------------------
IF SOMETHING DOES NOT WORK
-------------------------------------------------------------------------------------
 No "BB8-Drive" WiFi after reboot:
    - wait a full minute; keep the Pi within a few metres of the phone
    - join with Ethernet or your home WiFi and run:  nmcli connection show     (should list BB8-Hotspot)
    - then:  sudo nmcli connection up BB8-Hotspot ;  if there is an error, run setup.sh again
    - make sure the WiFi country is set:  sudo raspi-config nonint get_wifi_country
 Joined WiFi but the page does not open:
    - use exactly  http://192.168.4.1  (http, not https)
    - on the Pi:  systemctl status bb8-drive      and      journalctl -u bb8-drive -n 30
 Page opens but a motor does not turn:
    - wires on the right header pins? ENA/ENB jumper caps removed? common GND connected?
    - 9 V battery connected to 12V and GND?
 Wheel turns the wrong way:  set INVERT_RIGHT / INVERT_LEFT in config.h (see STEP 5).
 Pi reboots or the LED flickers when the motors start:  power problem. Use the 3 A power bank, a good
    USB-C cable, and never power the Pi from the L298N.
 I need internet on the Pi (updates):  the hotspot has no internet.  Use an Ethernet cable and do the
    update, or turn the hotspot off for a while:  bash bb8_wifi.sh off     (and  bash bb8_wifi.sh on  to bring it back).
 Test the program without any motors or wires (on the Pi or a Mac):   python3 test_bb8_drive.py
 Turn the program off for good:  sudo systemctl disable --now bb8-drive

-------------------------------------------------------------------------------------
FILES
-------------------------------------------------------------------------------------
 bb8_drive.py        the program (web server + motor control + failsafe)
 pi_config.py        the Raspberry Pi pin numbers, reads config.h and web_ui.h
 config.h            WiFi name/password and driving feel (same file as the Arduino one)
 web_ui.h            the phone page (same file as the Arduino one - the Pi serves it as is)
 setup.sh            one-command install (packages, hotspot, boot service)
 bb8_wifi.sh         hotspot on/off helper
 test_bb8_drive.py   self-test with fake pins (38 checks)
 BB8_Pi4_Wiring.png  wiring picture
 README.txt          this file
