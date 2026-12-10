# BB-8 Drive: phone controller

Drive the BB-8 chassis from your phone's web browser. The Arduino UNO R4 WiFi makes its own
WiFi network, so you don't need a router, an app store or any extra hardware.

## What's in this folder

| File | What it is |
|---|---|
| `BB8_Drive/BB8_Drive.ino` | Main sketch. Open this one in the Arduino IDE. |
| `BB8_Drive/config.h` | **Settings**: WiFi name and password, pins, motor direction, speed feel |
| `BB8_Drive/motors.h / .cpp` | Turns the stick positions into motor speeds (mixing, deadzone, ramp) |
| `BB8_Drive/protocol.h / .cpp` | Reads the commands from the phone and stops the motors if they stop arriving |
| `BB8_Drive/network.h / .cpp` | The WiFi network and the small web server |
| `BB8_Drive/status.h / .cpp` | Status icons on the board's LED matrix |
| `BB8_Drive/web_ui.h` | The phone page, packed into the sketch (made from `web/`) |
| `web/` | The phone page source (HTML/CSS/JS, manifest, icon) |
| `make_web_ui.py` | Rebuilds `web_ui.h` after you edit `web/index.html` (run: `python3 make_web_ui.py`) |

## 1. Install the Arduino IDE

1. Download **Arduino IDE 2** from https://www.arduino.cc/en/software and install it.
2. Open it. Go to **Tools > Board > Boards Manager**, search **"UNO R4"** and install
   **Arduino UNO R4 Boards**.

## 2. Upload the sketch

1. Open `BB8_Drive/BB8_Drive.ino` (keep all the files together in the `BB8_Drive` folder).
2. Open the `config.h` tab and change `AP_PASSWORD` to your own password (8 or more characters).
3. Plug the UNO R4 WiFi into your computer with a USB-C cable.
4. Pick **Tools > Board > Arduino UNO R4 Boards > Arduino UNO R4 WiFi** and pick its port in **Tools > Port**.
5. Lift the robot so the wheels are off the table, then click **Upload** (the arrow button).
6. Optional: open **Tools > Serial Monitor** at 115200 baud. You should see `access point 'BB8-Drive' ready`.

The LED matrix shows what is happening:

| Icon | Meaning |
|---|---|
| WiFi waves | Ready, waiting for your phone |
| Check mark | Phone connected, robot standing still |
| Circle (BB-8) | Driving |
| X | WiFi problem (see Troubleshooting) |

## 3. Connect your phone

1. Turn on the robot (both 9 V batteries).
2. On your phone, open **WiFi settings** and join **BB8-Drive**. The password is the one in
   `config.h` (default `rollbb8go`). If the phone says "No internet", choose **Keep / Stay connected**.
3. Open Safari (iPhone) or Chrome (Android) and go to **http://192.168.4.1**.
4. Turn the phone sideways.

## 4. Make it feel like an app (Add to Home Screen)

- **iPhone (Safari):** tap the **Share** button, then **Add to Home Screen**, then **Add**.
- **Android (Chrome):** tap the **three dots** menu, then **Add to Home screen** (or **Install app**).

Now there is a BB-8 icon on your home screen. It opens full screen with no browser bars.
Join the BB8-Drive WiFi first, then tap the icon.

## 5. Driving

- **Left stick:** up = forward, down = backward.
- **Right stick:** left/right = turn. Push both sticks together to drive in curves.
- **SPEED slider:** top speed limit (start low, about 40-60%).
- **STOP:** stops the motors immediately.
- **"2 sticks / 1 stick" button:** in 1-stick mode the left stick does everything.
- The dot at the top turns **green** when the phone is talking to the robot.

**Safety:** the robot stops by itself if your phone stops sending (WiFi drops, you switch apps,
or the screen locks) for about 0.4 seconds. When you let go of a stick it springs back to the
middle and the robot stops.

## 6. A wheel spins the wrong way?

Lift the robot, push the left stick **forward** and watch both wheels.

- If the **right** wheel spins backward: in `config.h` set `#define INVERT_RIGHT true`.
- If the **left** wheel spins backward: set `#define INVERT_LEFT true`.
- Upload again. (Swapping that motor's two wires on the L298N does the same thing.)

If forward is right but the robot turns the wrong way, the motors are swapped: the right
motor must be on OUT1/OUT2 and the left motor on OUT3/OUT4.

Other settings in `config.h`: `MIN_PWM` (raise it if the motors hum but don't move at low speed),
`RAMP_STEP` (lower = smoother starts), `TURN_GAIN_PCT` (lower = gentler turning),
`FAILSAFE_MS`.

## 7. Wiring (from the chassis Assembly Notes)

| L298N | UNO R4 WiFi |
|---|---|
| ENA | D5 |
| IN1 | D4 |
| IN2 | D7 |
| ENB | D6 |
| IN3 | D8 |
| IN4 | D12 |
| GND | GND (common ground) |

- Right motor -> OUT1/OUT2, left motor -> OUT3/OUT4.
- 9 V battery #1 -> L298N 12V and GND. 9 V battery #2 -> switch -> UNO VIN, and its minus to UNO GND.
- Pull the ENA and ENB jumpers off the L298N, or the speed control won't work.
- The HM-10 Bluetooth module is **not needed** for this controller. You can unplug it.

## Troubleshooting

- **Never connect the L298N "5V" pin to the UNO.** The UNO has its own battery. Joining two
  5 V supplies can damage the board.
- **Common ground:** the L298N GND must be wired to a UNO GND, or the motors twitch or don't move.
- **9 V batteries sag fast** under motor load. If the robot gets slow, the board resets, or WiFi
  drops when you speed up, put in a fresh motor battery. The L298N also loses about 2 V.
- **Can't see BB8-Drive in the WiFi list:** check the matrix shows the WiFi waves; press the
  UNO's reset button; make sure `AP_PASSWORD` is at least 8 characters.
- **Page won't load:** type `http://192.168.4.1` exactly (http, not https). Turn off mobile data
  for a moment if the phone keeps trying the internet.
- **Dot stays red:** the phone left the BB8-Drive network (phones sometimes switch back to a
  network with internet). Rejoin it.
- **Motors hum but don't turn at low speed:** raise `MIN_PWM` in `config.h` (try 110).
- **Using your home WiFi instead:** set `WIFI_MODE` to `WIFI_MODE_HOME` and fill in `HOME_SSID`
  and `HOME_PASSWORD`. The Serial Monitor prints the address to open. If joining fails, the robot
  makes its own BB8-Drive network instead.

## How the phone talks to the robot

About 15 times a second the page requests `http://192.168.4.1/cmd?t=<throttle>&s=<steer>&v=<speed>&q=<n>`
(`t` and `s` are -100..100, `v` is 0..100). `stop=1` stops the robot. The reply is JSON, for example
`{"ok":1,"q":12,"l":180,"r":140,"fs":0,"up":35}`. `l` and `r` are the motor PWM values and
`fs` = 1 means the robot is stopped.

## Head status light + Connected/Disconnected sounds

- When the page connects to the robot it shows **Connected**, plays rising tones and says "Connected".
  When the link is lost it shows **Disconnected**, plays falling tones and says "Disconnected".
  Tap **Tap to start** once when the page opens (phones only allow sound after a tap). **Sound on/off** mutes it.
- The BB-8 head (XIAO ESP32-C3, `Head/Head v3/BB8_Head_Status_Light`) joins BB8-Drive and reads
  `http://192.168.4.1/status`, which answers `{"app":1}` while the app is sending commands
  (within `APP_LINK_MS` in `config.h`). Its LED is on while the app is connected.
- The head's WiFi password is in its own `head_config.h`; keep it the same as `AP_PASSWORD`.

## AI head (Head v4) - "Chat" button

- The AI needs internet, so for chatting the UNO and the head both join your **phone hotspot** (or home WiFi):
  in `config.h` set `WIFI_MODE` to `WIFI_MODE_HOME` and fill in `HOME_SSID` / `HOME_PASSWORD`.
  At start-up the LED matrix scrolls the robot's address (twice) - open that address on the phone.
  (Needs the **ArduinoGraphics** library: Library Manager > "ArduinoGraphics". Without it the sketch still works,
  the address just isn't scrolled - read it in the Serial Monitor instead.)
- If the hotspot isn't found, the UNO falls back to its own BB8-Drive network: driving works, chatting doesn't.
- Tap **Chat**: type to BB-8 or hold **Hold to talk** (the head's microphone listens while you hold).
  BB-8 answers out loud from the head and the conversation shows in the panel.
  "head at" = `bb8-head.local`; if that doesn't work (some Android phones), type the IP the head's screen shows at start-up.
- Driving traffic still goes only to the UNO; the chat goes straight to the head, so driving is unchanged.
