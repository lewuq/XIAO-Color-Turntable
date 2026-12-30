<p align="center">
  <img src="docs/cover.svg" width="100%" alt="XIAO Color Turntable. A rainbow record with seven notes, an optical arm and a spectrum waveform.">
</p>

<p align="center">
  <b>English</b>　/　<a href="README.zh-CN.md">简体中文</a>
  <br><br>
  <a href="#first-spin">▶ First spin</a>　 · 　<a href="#paper-records">💿 22 paper records</a>　 · 　<a href="https://github.com/lewuq/XIAO-Color-Turntable/raw/refs/heads/main/discs/Color-Records-22.zip">↓ Download ZIP</a>　 · 　<a href="hardware/01_打印件">🧩 STL files</a>　 · 　<a href="#controls">🎛 Controls</a>
</p>

# XIAO Color Turntable

**v1.3.0 · Wi-Fi + UART**　[Wiring](#uart)　·　[Previous dual-Wi-Fi firmware](https://github.com/lewuq/XIAO-Color-Turntable/tree/dual-wifi)

**Draw a melody on paper.** A sensor on the arm reads each color as it passes. Hue picks the note, saturation shapes the volume, and the width of the stripe sets how long the color stays under the sensor. At the default 8 RPM, one revolution takes 7.5 seconds.

With the default **Air** preset, painting a red flower blue moves its pitch from 293.66 to 587.33 Hz. Auto keeps turning through short gaps and stops only after more than four continuous seconds without a valid color.

<p align="center">
  <img src="docs/turntable.png" width="49%" alt="Assembled tree-stump turntable render">
  <img src="docs/assembly.png" width="49%" alt="Exploded view of the platter, hub, motor plate and reading arm">
</p>

<a id="paper-records"></a>

## 💿 22 printable paper records

**[Download all 22 designs (ZIP, 26 MiB)](https://github.com/lewuq/XIAO-Color-Turntable/raw/refs/heads/main/discs/Color-Records-22.zip)**　·　[Print two per A4 sheet (PDF)](discs/print/全套唱片_22张_A4双拼.pdf)　·　[Pick one design (PDF or PNG)](discs/README.md)

Choose from **15 illustrations**, **3 original musical loops**, **1 seven-color test disc** and **3 blank templates**. The ZIP includes individual PDFs, 2400 × 2400 PNGs and ready-to-print A4 sheets. Match the number in the preview to the filename.

[![All 22 paper records, from Tidal Moon through the seven-color test disc and three drawing templates](discs/print/00_全部卡纸预览.png)](discs/print/00_全部卡纸预览.png)

**First spin** · Try **01 Tidal Moon** with the **Air** preset at 8 RPM. Place the sensor 42 mm from the center. Move it inward to hear another path through the artwork.

**Draw your own** · Print [two blank discs](discs/print/纯空白卡_A4一页两张.pdf) or [the 8-sector and 16-step templates](discs/print/分格空白卡_A4一页两张.pdf). Fill adjacent sections with the same color to hold a note longer.

Print the 11-page set on matte white A4 paper at **100% / Actual size**. Check the 50 mm scale, cut around the 120 mm disc and punch the 7.2 mm center hole. The dashed lines are drawing guides.

### 🎚 Two boards, one instrument

| Part | What it does |
| --- | --- |
| [Audio](audio) · XIAO ESP32S3 Plus | Samples the TCS34725, controls the lamp, synthesizes audio at 44.1 kHz, applies EQ and spatial effects, and drives the ES8388 over I²S. Stores the sound and sensor settings. Wi-Fi stays off. |
| [STEP](STEP) · XIAO ESP32S3 Plus | Hosts Ring-Audio, the web console, diagnostics and OTA for both boards. Drives the TMC2209, measures speed with the AS5600 and handles local stops. |
| [Shared firmware](shared) | Framed, authenticated UART transport, control messages, update handling and the STEP web interface. Keep this directory for both builds. |

The audio board requests motion after two matching color samples and waits for a running report before sounding a note. In Auto, the last note keeps its pitch and intensity for 1.5 seconds across a gap, then fades. A newly confirmed color takes over immediately. STEP keeps spinning until the rejected readings last longer than 4 seconds. Any valid color resets the timer, even during a color change. Low saturation, darkness and overexposure all count as gaps. Sensor loss and safety stops bypass the timer. The reader stays active. Two matching color samples restart the platter, even after a long pause. If the disc stops on a blank, bring a colored area under the sensor or move the arm. The boards operate without a phone or router. Loss of UART feedback stops the motor and mutes playback within the 550 ms watchdog window. Manual motion requires another command after a link failure.

<a id="uart"></a>

## Three-wire UART

Power down both boards before wiring. Use 3.3 V logic, a shared ground and short leads clear of the motor phases. Verify pin numbers on your V1.0 boards. Leave CN1 pin 3 disconnected and insulated when the boards have their own supplies.

| Audio test point | Direction | STEP Grove UART (CN1) |
| --- | :---: | --- |
| TP15 · D18 / GPIO12 · TX | → | Pin 1 · D7 / GPIO44 · RX |
| TP16 · D19 / GPIO11 · RX | ← | Pin 2 · D6 / GPIO43 · TX |
| TP8 or TP12 · GND | ↔ | Pin 4 · GND |

On audio, TP15 and TP16 sit between the lamp and sensor interrupt pads. On STEP, **D19 is a stop button**. Use CN1, not the CAN sockets. UART2 runs at 115200 baud, 8N1. UART1 on STEP stays dedicated to the driver and USB CDC remains independent.

**Migration from 1.2.7** · Keep the original keys and update both boards. For the first wired setup, flash audio first and then STEP by USB with motor power disconnected. Mixing these branches leaves the boards unable to communicate. On migration with a stored profile, the audio board starts in Stop. Check the web status and lower volume before selecting Auto.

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

5. **Calibrate, then play.** Open the STEP console at `http://192.168.41.1/` and select **立即停止** (Stop). Check the fill light, hold white paper at the playing distance and press **采集白纸** (Sample white). Aim for clear readings from 55 to 20299 at the default threshold. Test the seven swatches at low volume and speed, then choose **有色自动** (Auto) with a color under the sensor.

## Controls

Connect to **Ring-Audio** on 2.4 GHz, hosted by **STEP**, and open `http://192.168.41.1/`. The user is `seeed`. Use your local credentials. There is no second AP. On this trusted local network the console uses HTTP Basic. Do not expose it to the internet.

Use **− / +** for 1 RPM speed changes (1–33 RPM) or 1 percentage point of volume and fill light. Stop, Auto, Manual, calibration, presets and note assignments use the same console. STOP takes priority over queued actions. The D15 and D19 buttons on STEP work locally.

The UART link sends state every 50 ms in normal operation. Each frame uses COBS, CRC-16, HMAC-SHA256, a boot ID and a sequence number. The two-way timestamp echo checks both directions of the cable. The receiver acknowledges numbered commands. Disconnecting a phone does not interrupt playback.

<details>
<summary>🎛 Preview the console without hardware (earlier screenshot)</summary>

![Offline console preview](控制台演示.png)

Open [控制台演示.html](控制台演示.html) locally after cloning. The demo supports preset changes and frequency edits. It is silent and sends no motor commands.

</details>

## 🎹 One-tap presets and tuning

Open **声音预设** in the STEP console. Air is the default. Each button changes the seven base frequencies, harmonics, attack, sustain and delay. These are original instrument settings. The pattern on paper supplies the rhythm and order of notes.

**To audition a pitch**, stop the motor and tap ▶ beside a note. Each preview lasts 0.85 seconds at up to 30% volume. Type 65.00–2000.00 Hz in 0.01 Hz increments, or use ±1 Hz. The octave switch doubles all seven pitches. The readout shows the actual fundamental. Changing a preset replaces edits and resets the octave, preserving the color mapping. After a pause of about 1.8 seconds the audio board saves the active settings.

| Preset (Hz) | Do | Re | Mi | Fa | Sol | La | Si |
|---|---:|---:|---:|---:|---:|---:|---:|
| **Air** | 293.66 | 329.63 | 369.99 | 440.00 | 493.88 | 587.33 | 659.25 |
| Pop | 196.00 | 220.00 | 246.94 | 293.66 | 329.63 | 392.00 | 440.00 |
| Classical | 261.63 | 293.66 | 329.63 | 349.23 | 392.00 | 440.00 | 493.88 |
| Hip-hop | 220.00 | 261.63 | 293.66 | 311.13 | 329.63 | 392.00 | 440.00 |
| Western | 329.63 | 369.99 | 415.30 | 440.00 | 493.88 | 554.37 | 587.33 |
| R&B | 174.61 | 207.65 | 261.63 | 311.13 | 349.23 | 392.00 | 466.16 |
| Music Box | 523.25 | 587.33 | 659.25 | 783.99 | 880.00 | 1046.50 | 1174.66 |

A separate sensor task on core 0 sends the latest reading to the control loop. The 44.1 kHz synthesizer on core 1 fades out before each pitch change. A soft limiter keeps the output below full scale. The fill-light PWM runs at 25 kHz. The [motor logic](STEP/src/motion.h) follows the same confirmed color state as the audio board in Auto. A link failure, sensor loss in Auto, Stop or OTA disables the drive. After an explicit Stop, select Auto again to enable color-triggered motion.

**Effects** · Three EQ bands adjust by ±6 dB. Delay and reverb controls scale the preset’s wet mix and cross-feedback. With all bands at 0 dB and both effects at 100%, the original sound is preserved. Delay lines use about 78 KiB of PSRAM, with an internal RAM fallback and dry playback if both allocations fail. The console reports the actual placement. Audio uses NVS to keep effects, frequencies and calibration across ordinary OTA updates.

## 🎼 The seven notes

| Ink | Hue in degrees, upper bound excluded | Slot | Classical Hz |
| --- | --- | --- | ---: |
| 🔴 Red | 335–360 or 0–16 | Do | 261.63 |
| 🟠 Orange | 16–43 | Re | 293.66 |
| 🟡 Yellow | 43–75 | Mi | 329.63 |
| 🟢 Green | 75–165 | Fa | 349.23 |
| 🩵 Cyan | 165–205 | Sol | 392.00 |
| 🔵 Blue | 205–260 | La | 440.00 |
| 🟣 Violet | 260–335 | Si | 493.88 |

[Color classification](shared/model.h) normalizes white-balanced RGB to 0–255. Auto uses the same saturation threshold during playback and while stopped. The default minimum is 12%. The clear channel must be at least the configured floor and below 20300. Rejected samples still show their measured saturation. More saturated colors play louder.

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

The sensor (0x29) shares I²C with the ES8388 (0x10). It uses an active-low interrupt with polling fallback. Verify separate INT and LED control inputs before connecting the 25 kHz PWM signal. Do not tie the GPIO outputs together. The audio board uses D15 for amplifier enable, D1/D2/D3 for I²S clocks and D6 for data.

On STEP, D2 is STEP, D3 DIR, D11 EN and D1/D0 UART. Check the 284 mA RMS setting and 3200 steps/revolution against your hardware. Stop requests can also come from D15 or D19 on this board.

At 115200 baud, send `STATUS` plus a newline to audio for a short sensor trace. With STEP disconnected and audio out of Stop mode, send `SPEAKER` for a seven-note test. For a host-side logic check run `g++ -std=c++17 tests/model.cpp -o model-test` and execute the resulting program.

</details>

### 📡 Updating a pair

After migration, select **立即停止** and wait for confirmation. Open **固件升级** on STEP and select the matching target. Upload `release/STEP.ota` for STEP or `release/audio.ota` for audio. STEP writes its own package locally. Audio updates travel in acknowledged UART blocks of up to 768 bytes. Keep the page open, both boards powered and the cable connected for several minutes. Wait for the target to reboot and recheck UART status. Update only one board at a time.

The target checks the role, length and HMAC before selecting the new image. An interrupted update may require a retry. Check the version after a lost final acknowledgement. Keep the original keys, partition layout and NVS. There is no automatic health rollback. USB recovery is required if the device no longer boots.

The renders illustrate the intended assembly. Verify clearances, optical distance, actual motor speed, audio output and update recovery on your hardware.

### Dual serial diagnostics

Install pyserial, close other serial monitors and run `python tests/serial_health.py --audio COM19 --step COM10 --seconds 30`. It sends STATUS only. It reports round-trip times and changes in link drop, sensor frame and I²S write error counters. Compare a stopped preview with normal playback to help isolate a noisy transition, a lost connection or interference while the motor runs.

Only STEP runs Wi-Fi (AP, channel 6). The console shows UART errors, disconnects, audio and I²C errors, internal heap and PSRAM statistics. Its rolling log includes STEP events and the latest audio event in each status frame. Save it before a restart. Full local output is available over USB.

**Offline checks** · Compile and run `tests/model.cpp`, `tests/audio.cpp` and `tests/uart.cpp` separately with C++17. Pass `release/audio.ota` to the UART test to replay the package through the frame decoder and a mock flash writer. The packager independently checks HMAC and role binding. These checks do not exercise the physical cable, motor, speaker or flash partitions.

In the STEP log, `Motor off: blank >4s` means the reader saw no valid color for over four seconds. `Motor off: link timeout` indicates a communication interruption, even if the last reported color was valid. Check the `drops` counter on both ports.
