# BB-8 Pocket Pilot — no XIAO required

This is the **phone app** for the UNO R4 WiFi drive chassis. The phone listens, runs the AI, speaks, and sends joystick commands. The Arduino keeps running its existing motor sketch. There is no API key, account for the AI, head address, or always-on microphone. You do not need a laptop near the robot after installation.

## What to do with the 8 Ω speaker

**Leave the loose speaker disconnected.** Both outputs of the L298N are already driving wheels. A spare UNO pin (including the A0 audio/DAC pin) can supply a signal, not the current a passive 8 Ω speaker needs. Do not connect it directly to the Arduino or across a motor. A second microcontroller is not inherently required for voice and driving to coexist.

With just your listed parts, BB-8 speaks from **your phone**. If you already have a powered Bluetooth speaker, you can select it as the phone’s media output before joining the robot’s Wi-Fi. If you want to use **your particular 8 Ω speaker** inside BB-8, one possible audio path is a **Bluetooth receiver with a built-in audio power amplifier** rated for an 8 Ω speaker of its wattage: phone → Bluetooth → amplifier speaker output → speaker. A line-output-only receiver is not enough. That route uses the phone’s normal audio output, not the UNO, and leaves both motor channels available. Nothing needs to be purchased to use the phone-speaker version.

## Install on your phone

This is a native iPhone/Android app, **not** the page at `192.168.4.1` and **not** an Expo Go app. The local AI and microphone use native libraries. The first build needs internet on your Mac.

1. Install **Node.js 24 LTS** (with npm) on your Mac if it isn't already installed.
2. Set up **only the platform you use**:
   - **iPhone:** Install full Xcode with iOS support and CocoaPods. Open Xcode once to finish setup, select it under **Xcode → Settings → Locations → Command Line Tools**, and add your Apple ID under **Accounts** for device signing. Plug in your unlocked iPhone, trust the Mac and enable Developer Mode if prompted.
   - **Android:** Install Android Studio with the Android SDK, Platform-Tools and the required SDK platform/build tools. Use its bundled JDK or set `JAVA_HOME` to a compatible JDK. Enable **Developer options → USB debugging** on your phone, plug it in with a data cable, and accept the debugging prompt.
3. Double-click **`Install BB8.command`** in this folder and choose **iPhone** or **Android USB**. The launcher checks your tools, then builds a standalone release in a separate build directory. It never builds inside the original `Bb8 app`. For iPhone, follow the printed steps to select your signing team and phone and click **Run** in Xcode. For Android, **APK only** is also available if you want to copy the installer to your phone later.

**Arduino:** If the original web joystick already drives the chassis at `http://192.168.4.1`, **do not re-upload or change anything**. Otherwise, with the wheels lifted, open the existing `Bb8 app/BB8_Drive/BB8_Drive.ino` in Arduino IDE → select **Arduino UNO R4 WiFi** → select the USB port → **Upload**. Use the existing AP configuration. No motor pins or firmware settings changed in this version.

## First use (order matters)

1. **On normal internet Wi-Fi**, open **Chat → Download offline AI**. Wait for **Local AI ready**. The download is 271 MB; leave at least 310 MB free for the model. Ask *“What is a droid?”* to test local chat. AI replies are short and can be mistaken; they do not steer the motors.
2. Tap **Test speaker**. It uses the phone’s selected media output. If silent, unmute the app, check media volume, and on iPhone turn off Silent Mode. Install an English system voice if necessary.
3. Tap **Speak**. Allow microphone/speech access. If the permission dialog interrupted recording, tap **Speak** again. Say *“Tell me a space joke”*, then pause or tap **Finish**. The app shows what it heard and sends the **final** transcript automatically. Partial or cancelled recordings never drive the robot. Recordings aren’t saved.
4. For offline dictation, use a phone with on-device English recognition. On a supported Android phone, tap **Set up offline English dictation** while still online. On iPhone, enable English dictation and allow any required language download. If your device or speech service doesn’t support it, **type** instead; chat and driving do not require microphone permission.
5. **Lift the wheels.** Join **BB8-Drive** in your phone’s Wi-Fi settings using the existing project password. Choose to stay connected without internet. Open **Drive**; wait for **Drive linked**. Allow local network access if asked. Use only one controller at a time: close the old web joystick before driving from this app.
6. Start with low speed. On **2 sticks**, left is throttle and right is steering. On **1 stick**, one thumb does both. Release to stop. Tap the red **STOP** at any time. In **Chat**, type or say *“turn left for one second”*. The move ends on its own. Also try *“back up”* or *“stop”*. Try disconnecting Wi-Fi with the wheels up: motion should stop, and reconnecting must not replay it.

## What the drive words mean

- Forward, back, left and right are timed, one-at-a-time moves. Default: one second. Accepted duration: **0.25–2 seconds**, e.g. *“BB-8, roll forward for half a second.”* The speed slider still applies.
- The app has no distance, angle, camera or obstacle sensor. “Turn left” is a timed spin, not a measured 90° turn. Unsupported compound instructions are not run as a series of moves.
- Only a whole **user instruction** can request a move. Text **generated by the AI** is displayed and spoken, never executed. Losing the drive link drops pending motion; the existing UNO firmware also starts its failsafe stop after about 400 ms without drive commands.
- You can switch back to Drive while a reply is being spoken. Touching a joystick takes over from a timed move; backgrounding the app requests a stop and cancels listening.

## If something doesn't work

- **Chat works, no drive link:** Check the phone is still on BB8-Drive, the UNO is in access-point mode at `192.168.4.1`, and the app has local-network permission. `http://192.168.4.1/status` in the phone browser is a read-only connectivity check. A reply there means the Arduino is reachable.
- **Driving works, AI download fails:** The robot Wi-Fi has no internet. Rejoin internet Wi-Fi for the download; rejoin BB8-Drive afterwards. Interrupted or invalid downloads can be retried.
- **Dictation fails on the robot Wi-Fi:** Verify the English speech pack on normal Wi-Fi first. The app asks for on-device recognition; it does not silently upload audio for transcription. Driving by text works even before downloading the chat model.
- **Voice comes from the wrong place:** Select the desired **media audio output** in your phone’s system controls. Tap **Test speaker** before recording. The Wi-Fi connection to the UNO carries motor commands, not audio.

## Verification

With Node 24, run `npm test` from this folder. The tests simulate the UNO and phone APIs: they are repeatable without moving any hardware. They do **not** verify the physical wheel direction, actual phone permissions, microphone quality or speaker volume. Use the wheels-up first-use steps above for those checks.

The pinned model was downloaded, matched against its published SHA-256, and generated a real offline reply on an Apple Silicon Mac. Both phone platforms’ release JavaScript bundles were exported. These are software checks, not a claim that a native app was installed on the robot owner's phone.

The on-device model is [SmolLM2-360M-Instruct](https://huggingface.co/HuggingFaceTB/SmolLM2-360M-Instruct), via [bartowski’s GGUF quantization](https://huggingface.co/bartowski/SmolLM2-360M-Instruct-GGUF) (Apache 2.0). The download URL is pinned to a specific revision in `brain.js`.
