# BB-8 Project — Context for AI Assistants

## Who / what
Naga Sandeep Chintalapati, high-school senior (EDD/engineering class). A beginner with Arduino and wiring:
give simple, step-by-step instructions and ready-to-use code with clear wiring tables.
The project is a rolling BB-8 robot: a 3D-printed sphere with a drive chassis inside, plus a head
held on top by magnets.

## Tools and printer
- Mac, Arduino IDE, Fusion 360 (CAD), Bambu Studio (slicer).
- Printer: Bambu Lab P1S, 0.4 mm nozzle, Textured PEI plate, Bambu PLA Basic only (no PETG).

## Hard rules (always follow)
- Joints use **M3 bolts + M3 nuts only** (captive nut pockets/slots). No tape or glue in joints
  (CA glue is OK only as a fallback for loose magnets).
- **Edit files in place.** No "v2-copy" or "final-final" duplicates, and no waste files.
- **Ask before deleting anything.** Deletions go to the Trash, never `rm`.
- Reprint only the parts that changed, to save filament.
- Print plates (.3mf) go in `~/Downloads`. STLs and notes go in the project folders below.
- **Never print, paste or repeat the WiFi password** from `config.h`.
- Nothing gets bought without his approval.
- If he says a problem is "not code", don't change code.
- Magnet holes and other functional holes must print with **no support material inside them**
  (orient the part so the cavities open upward).

## Folder map
- `BB8 Body/`: hemisphere shells (top and bottom, STL + Print Ready 3mf).
- `BB8 Body/Chassis/`: drive chassis.
  - Parts: Base, Deck (holds the Arduino), Battery Tray v2, L298N Bracket v2, Magnet Mast Post.
  - `Magnet Mast Cap v8` (STL, Print Ready 3mf, Notes, Preview).
  - `TT to VEX Wheel Adapter v2 (slim).stl` + Assembly Notes.
  - `Magnet Fit Test` (3-magnet cup test).
  - Assembly notes and the wiring schematic/checklist.
- `Head/Head - Plain/`: the CURRENT head, a plain printed dome + base that follows the mast by magnets
  and slides on the ball.
- `Head/Head v6.3 - No Screen/`: an older electronics head (XIAO, LiPo, amp). Parked, kept for later.
- `Head/Head v4 - AI Assistant/`: XIAO head firmware. It polls the drive's `/status`.
- `Bb8 app/BB8_Drive/`: the **drive firmware for the Arduino UNO R4 WiFi** (main sketch `BB8_Drive.ino`;
  tune settings in `config.h`).
- `Bb8 app/BB8_Drive_Pi4/`: a Raspberry Pi 4 port of the same drive (Python). It was written because the
  R4 seemed dead. Tested with mock GPIO only. See its README.
- `Bb8 app/web/` + `make_web_ui.py`: phone web app source. It is generated into `web_ui.h`.

## Drive electronics
- TT gear motors + L298N driver. Motors run from a 9 V battery for now (a 6×AA pack would be stronger).
- The drive makes its own WiFi network (AP mode, SSID `BB8-Drive`). The phone opens `http://192.168.4.1`.
  It has a 400 ms failsafe (motors stop if the phone goes quiet).
- Arduino → L298N pins:

  | Arduino pin | L298N pin |
  |---|---|
  | D5 | ENA |
  | D4 | IN1 |
  | D7 | IN2 |
  | D6 | ENB |
  | D8 | IN3 |
  | D12 | IN4 |

  The ENA/ENB jumper caps are removed, and the grounds are shared.
- Pi 4 → L298N (physical header pins):

  | Pi pin | L298N pin |
  |---|---|
  | 32 | ENA |
  | 29 | IN1 |
  | 31 | IN2 |
  | 33 | ENB |
  | 35 | IN3 |
  | 37 | IN4 |
  | 39 (GND) | GND |

  The Pi is powered from a 5 V / 3 A USB-C power bank.
- His spare UNO R3 clone (CH340) can't run this firmware (no WiFi).

## Current settings and known issues (Dec 2026)
- The chassis was tipping and climbing inside the ball instead of rolling it. Simulation showed the
  motors' start torque is far bigger than the chassis can resist, and there is little room for low
  ballast (about 12–14 mm under the Base). Fix: gentler motor settings in `config.h` (both the Arduino
  and Pi copies):
  - `MIN_PWM` 50 (was 90)
  - `MAX_PWM` 85 (was 255)
  - `RAMP_STEP` 1 (was 12)
  - `RAMP_INTERVAL_MS` 20 (was 10)

  If a wheel only buzzes, raise `MIN_PWM` to 60–70. About 40 g of ballast is taped low.
- Turning is weak. Turn slowly, or stop and spin in place.
- Wheels: VEX 2.75" traction wheels on printed TT-to-VEX adapters. The adapter has a 5.78 mm D-bore
  (4.03 mm across the flats), an M3×8 set-bolt, and a clamp collar (M3×10). The adapter and collar are
  two bodies in one STL; to print one alone, use Split → To Objects in Bambu Studio.
- Magnets: 10×3 mm neodymium discs, **stacked 3 per cup**. Cup size is a 10.7 mm bore with 3 crush ribs
  10.4 mm across, a 0.4 mm chamfer, and about 9 mm depth. There is a 3 mm push-out hole behind each cup.
  This size is confirmed by a fit test. There are 3 cups in the Mast Cap v8 and 3 in the Head - Plain base.
- Mast hardware:
  - The cap is held to the post by one M3×16 bolt into the post's M3 hole.
  - The post is clamped in the Deck socket by an M3×8 with a captive nut in a slot.
- The Mast Cap prints flipped (skin-down, cups facing up) so no supports land in the holes. Don't rotate it.

## How to help
- Explain things simply, step by step, and keep answers short.
- For code changes, edit in place, keep `config.h` the place for tunable values, and list exactly what
  changed and how to upload it (Arduino IDE → board "Arduino UNO R4 WiFi" → port → Upload).
- For printed parts, give the print time and grams, the M3 hardware list, and which file to print.
  Remind him to reprint only what changed.
