# BB-8 Droid (EDD Capstone)

A 3D-printed rolling BB-8. An Arduino UNO R4 WiFi drives a chassis inside the ball, a head rides on top held by magnets, and a phone web app controls it over the robot's own WiFi network.

## For AI assistants: read these first
1. **`AGENTS.md`**: who I am, hard rules (M3 bolts and nuts only, edit files in place, never show the WiFi password), printer settings, wiring tables, folder map, and current known issues.
2. **`BB-8 Head Magnet Pull - Problem and Solutions.md`**: the current main problem (the head magnets are too weak through the shell), what has been tried, and the plan.

## Current status (Dec 2026)
- **Main problem:** the magnetic pull between the Mast Cap and the head is too weak through the 8 mm shell.
- **Fix in progress:** new 5 mm shell (v2) with a lap seam held by 8× M3×4 countersunk screws and nuts. Files: `BB8 Body/Body Hemisphere Top - Joints.stl`, `BB8 Body/Body Hemisphere Bottom.stl`, and test piece `BB8 Body/Test - Magnet Patch 3mm.stl`.
- The `Print Ready.3mf` files in `BB8 Body/` are the OLD 8 mm shell. Don't print them.
- The drive was tipping inside the ball; softer motor settings in `config.h` are the current fix.

## Folders
- `BB8 Body/`: shell halves, plus `Chassis/` (drive chassis, Mast Cap v8, wheel adapters, wiring)
- `Head/`: `Head - Plain` is the current head; v6.3 and v4 are older electronics heads (parked)
- `Bb8 app/`: Arduino drive firmware (`BB8_Drive/`), Raspberry Pi 4 version, and the phone web app
- `BB8 App: No ESP32/`: an older phone app (JavaScript)
- `CAD Source/`: Python scripts that generated the parts (their helper folders are missing, so they can't rebuild parts right now)
- `Capstone CAD/`: STEP files, multiviews, and renders (still show the old shell)

## Hardware
Arduino UNO R4 WiFi, L298N motor driver, TT gear motors with VEX 2.75" wheels, 10×3 mm neodymium magnets. Printed on a Bambu Lab P1S in PLA Basic.

## Not in this repo
`config.h` and `head_config.h` hold the WiFi password and are kept out by `.gitignore`.
