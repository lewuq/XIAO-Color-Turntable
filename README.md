<p align="center">
  <img src="docs/cover.svg" width="100%" alt="XIAO Color Turntable. A rainbow record with seven notes, an optical arm and a spectrum waveform.">
</p>

<p align="center">
  <b>English</b>　/　<a href="README.zh-CN.md">简体中文</a>
  <br><br>
  <a href="#first-spin">▶ First spin</a>　 · 　<a href="七色唱片_A4.svg">💿 Printable record</a>　 · 　<a href="hardware/01_打印件">🧩 STL files</a>　 · 　<a href="#controls">🎛 Controls</a>
</p>

# XIAO Color Turntable

**Draw a melody on paper.** A sensor on the arm reads each color as it passes. Hue picks the note, saturation shapes the volume, and the width of the stripe sets how long the color stays under the sensor. At the default 8 RPM, one revolution takes 7.5 seconds.

Try changing one red sector to blue. On the next pass, C becomes A. Draw a white gap and the turntable will stop there in Auto mode. Use Manual mode to play through gaps as rests.

<p align="center">
  <img src="docs/turntable.png" width="49%" alt="Assembled tree-stump turntable render">
  <img src="docs/assembly.png" width="49%" alt="Exploded view of the platter, hub, motor plate and reading arm">
</p>

### 🎚 Two boards, one instrument

| Part | What it does |
| --- | --- |
| [Audio](audio) · XIAO ESP32S3 Plus | Reads a TCS34725, drives the fill light, synthesizes a 44.1 kHz tone and plays it through the ES8388 speaker output. Stores the settings. |
| [STEP](STEP) · XIAO ESP32S3 Plus | Drives the motor, reports speed and checks AS5600 feedback when a valid magnet is present. Falls back to commanded step rate without feedback. |
| [Shared firmware](shared) | Links the boards over 2.4 GHz Wi-Fi, serves the web console and handles authenticated OTA updates. Both builds need this directory. |

The audio board requests motion after two matching color samples and waits for a running report before sounding a note. Three neutral samples stop automatic playback. The two boards exchange authenticated UDP packets on port 34725 about every 50 ms. A link timeout of about 550 ms stops output. Disconnecting the phone alone does **not** stop the motor.

## First spin

1. **Print the [A4 record and swatches](七色唱片_A4.svg)** at actual size. Check the 50 mm scale, then cut the 120 mm disc and its 7.2 mm center hole. Use matching white stock for calibration.
2. **Dry-fit the [150 mm enclosure](#assembly)** with motor power disconnected. Secure the motor plate against lift and rotation before applying motor power.
3. **Build from the repository root.** Use Python 3, PlatformIO with the SeeedStudio platform and the `seeed-xiao-esp32-s3-plus` board definition. Both targets use Arduino and `default_8MB.csv`.

```sh
python keys.py
pio run -d audio
pio run -d STEP
python package_ota.py
```

For an existing pair, restore its original `shared/private.h` first. The key generator keeps an existing file. A new key set requires USB flashing **both** boards. The packaging step writes your local credentials to `本机连接信息.txt` and update files to `release/`. Keep the keys, credentials and built firmware private. On Windows with the default PlatformIO installation, `.\build.ps1` runs both builds and packaging after keys are in place.

4. **Flash each board by USB.** Check the ports with `pio device list`. The examples match this build's Windows ports. Override them for your machine.

```sh
pio run -d audio -t upload --upload-port COM19
pio run -d STEP -t upload --upload-port COM10
```

5. **Calibrate, then play.** Open either console and select **立即停止** (Stop). Check the fill light, hold white paper at the playing distance and press **采集白纸** (Sample white). Aim for clear readings from 55 to 20299 at the default threshold. Test the seven swatches at low volume and speed, then choose **有色自动** (Auto) with a color under the sensor.

## Controls

Connect to either hotspot, stay connected without internet and open its local address. Use the `seeed` account and your generated credentials. The STEP board joins Ring-Audio while hosting Ring-Step. No router or Bluetooth pairing is needed.

| 2.4 GHz hotspot | Console | Local update |
| --- | --- | --- |
| Ring-Audio | http://192.168.41.1/ | `release/audio.ota` |
| Ring-Step | http://192.168.42.1/ | `release/STEP.ota` |

Both consoles control Auto, Manual, Stop, speed (1–33 RPM), master volume, lamp intensity and polarity, white balance, thresholds and note assignment. Logs and updates belong to the board you opened. Download logs before restarting. Keep HTTP Basic access on a trusted local network.

<details>
<summary>🎛 Preview the console without hardware</summary>

![Offline console preview](控制台演示.png)

Open [控制台演示.html](控制台演示.html) locally after cloning. It uses simulated readings and sends no motor commands.

</details>

## 🎼 The seven notes

| Ink | Hue in degrees, upper bound excluded | Default | Hz |
| --- | --- | --- | ---: |
| 🔴 Red | 335–360 or 0–16 | C4 · Do | 261.63 |
| 🟠 Orange | 16–43 | D4 · Re | 293.66 |
| 🟡 Yellow | 43–75 | E4 · Mi | 329.63 |
| 🟢 Green | 75–165 | F4 · Fa | 349.23 |
| 🩵 Cyan | 165–205 | G4 · Sol | 392.00 |
| 🔵 Blue | 205–260 | A4 · La | 440.00 |
| 🟣 Violet | 260–335 | B4 · Si | 493.88 |

[Color classification](shared/model.h) white-balances raw RGBC readings and normalizes RGB to 0–255. The default saturation cutoff is 24%. Above it, the gain is `master × (0.2 + 0.8 × saturation)` with saturation expressed from 0 to 1. [The synth](audio/src/sound.h) blends slightly detuned sine waves, an octave overtone and two delays. A sustained color retriggers about every two seconds. No SD card or recorded track is required.

## Assembly

**Prototype · 12 [STL files](hardware/01_打印件) · millimeters · 100% scale.** Part 07 rests on a ledge. It needs an extra fastening method to prevent lifting and rotation. Check the sensor footprint and mounting holes against your board before printing the arm.

| Parts | Assembly notes |
| --- | --- |
| 01 · Stump | 150 mm tall, up to 200 mm across. Rear cutouts are 13.2 × 19.3 mm for the switch and Ø12.3 mm for DC. Provide insulated supports for the electronics. |
| 21 + 11–13 · Pivot | Mount the rear bracket using four M3 fasteners on a 24 × 26 mm pattern. Route the cable through the hollow shaft. Fit the sleeve pin in its slot and add the retaining ring. |
| 14–16 · Arm | Face the optics down and the connector toward the pivot. Adjust the 3 mm shim for clearance. Leave cable slack through the full swing. |
| 07 + 08 · Motor | Use **four copies of STL 08** between the Ø143 mm plate and the 42.3 × 42.3 × 23 mm motor. Check the 31 mm square M3 pattern and screw engagement. |
| 09 + 10 · Platter | Align the hub with the D shaft and trial-fit three M2 × 6 countersunk screws. Turn the loaded platter through a full revolution by hand with power off. |

For the stump on a Bambu P2S, start with PLA, a 0.4 mm nozzle, 0.20 mm layers, three walls, 10% infill and a 45 mm/s outer wall. Print open side up. Inspect the switch bridge and slice the smaller parts separately.

<details>
<summary>🔌 Wiring and bench checks</summary>

| TCS34725 on audio board | XIAO | Test point |
| --- | --- | --- |
| Power / ground | 3V3 / GND | TP13 / TP12 |
| SDA / SCL | D4 GPIO5 / D5 GPIO6 | TP10 / TP11 |
| INT | D16 GPIO10 | TP17 |
| LED control | D17 GPIO13 | TP14 |

The sensor (0x29) shares I²C with the ES8388 (0x10). It uses an active-low interrupt with polling fallback. Verify separate INT and LED control inputs before connecting the 2 kHz PWM signal. Do not tie the GPIO outputs together. The audio board uses D15 for amplifier enable, D1/D2/D3 for I²S clocks and D6 for data.

On STEP, D2 is STEP, D3 DIR, D11 EN and D1/D0 UART. Check the 284 mA RMS setting and 3200 steps/revolution against your hardware. Stop requests can also come from D15 or D19 on this board.

At 115200 baud, send `STATUS` plus a newline to audio for a short sensor trace. With STEP disconnected and audio out of Stop mode, send `SPEAKER` for a seven-note test. For a host-side logic check run `g++ -std=c++17 tests/model.cpp -o model-test` and execute the resulting program.

</details>

### 📡 Updating a pair

Stop playback and use each board's own OTA page. Update STEP first, wait for reconnection, then update audio and reselect Auto. Use only the matching `.ota` with the original keys. Normal OTA keeps the audio board's NVS settings, including note mapping, volume and calibration. Preserve the partition layout and avoid a full erase. USB recovery is required if the new image cannot boot.

The renders illustrate the intended assembly. Verify clearances, optical distance, actual motor speed, audio output and update recovery on your hardware.
