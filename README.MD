# KZR Firmware for Baofeng UV-K6x Radio

Firmware source code for the **Baofeng UV-K6x series** of radios.

This project is based on the CNT7 UV-K6x firmware source and contains modifications, fixes, and UI improvements developed for the **KZR Firmware** project.

The firmware is written in C and is designed to be compiled using GCC through the PlatformIO development environment.

---

## Features and Improvements

KZR Firmware includes several improvements and fixes to the original firmware, including:

* **S Meter + dBm Meter**

  * Added an S Meter for receive signal strength in Single, Dual, Tri, and Quad Watch layouts.
  * Displays an approximate dBm estimate between the existing per-band S1/S9 RSSI thresholds, using the conventional -121/-73 dBm references. It is not calibrated to the handset.
  * Displays numeric endpoint estimates (-121 to -73) outside that range; the dBm field is blank before reception and `---` for invalid RSSI during reception.

* **Roger Beep Audio Control**

  * Reduced Roger Beep loudness independently from receive audio, speaker volume, keypad tones, voice prompts, microphone gain, and transmit power.
  * Applied attenuation to the supported Local, Send, and Both Roger Beep paths without changing the tone sequence, frequency pattern, timing, or PTT release behavior.
  * Lowered the pitch of the available non-standard Roger Beep presets while preserving their sequence and duration.
  * Added six more Roger Beep presets (SONAR, DOUBLE TAP, TRILL, KNOCK, SIREN, RISER) plus new tone frequencies (420, 470, 560, 620, 720, 820, 860, 950, and 1100 Hz) for the presets that use them.

* **RSSI Filtering and Squelch Hysteresis**

  * Added RSSI exponential moving-average filtering to reduce display and squelch fluctuations.
  * Added stateful squelch opening and closing thresholds to prevent rapid toggling near the squelch boundary.
  * The meter uses the squelch-filtered RSSI when squelch is enabled, and raw RSSI when squelch is disabled.
  * Reset filtering state across receiver, transmitter, and radio-mode transitions.

* **Spectrum Analyzer**

  * Added a menu-accessible spectrum analyzer for sequential frequency sweeps using the active VFO frequency step.
  * Added a pre-scan range setup screen with a fixed `10.000 MHz` span.
  * Supports UP/DOWN start-frequency adjustment and VFO-style numeric start-frequency entry.
  * The end frequency is calculated automatically from the start frequency.
  * Added live start, end, current, and peak frequency indicators.
  * Added RSSI graphing, current-sweep peak detection, persistent peak tracking, and a graph peak marker.
  * Added a peak-tuning action that stops scanning and tunes the receiver without transmitting.
  * Preserved the existing exit behavior, returning from the live analyzer to the range setup screen.

* **Single Watch UI**

  * Added a Single Watch interface for improved radio status monitoring.

* **Redesigned Dual Watch UI**

  * Redesigned Watch interface for improved radio status monitoring.

* **Multi-Watch Monitoring**

  * Added Single, Dual-Watch, Tri-Watch, and Quad-Watch modes under the **Monitor** menu.
  * Tri/Quad modes poll A, B, C, and D in order; the A/B function key advances the priority TX selection independently.
  * Configure C and D as VFO or Memory from the appended Monitor C/D menu entries. Memory sources use an existing active memory channel; VFO receive frequencies and tuning steps are stored independently. C/D VFO tone, bandwidth, and power settings still use their corresponding A/B VFO profile; per-entry duplex-offset controls are not available.
  * In Tri/Quad, the VFO/MR key switches the arrow-selected entry between VFO and Memory without changing its priority TX selection. A Memory switch is rejected when its channel assignment is unavailable.
  * UP/DOWN, numeric frequency/channel entry, BAND, and scanning operate on the arrow-selected entry; memory scanning uses the existing scan list. VFO scan and tuning update that entry, and the final scan result is saved when scanning exits.
  * During valid reception in Tri/Quad, `RX` marks only the entry currently opened by the receiver; the TX-priority arrow remains independent.
  * Tri/Quad use one receiver sequentially, with roughly 100 ms idle dwell per source. The active source holds reception until squelch closes, and short transmissions on another source may be missed while it is not being polled. Transmit and scanning take priority; monitoring resumes afterward.

* **Type Mismatch Fixes**

  * Fixed type mismatches within the firmware source that could cause compilation issues or unexpected behavior.

* **Boot Menu Fix**

  * Fixed the broken boot menu functionality.

* **DTMF Hang Fix**

  * Fixed an issue with DTMF functionality that could cause the radio to hang or become unresponsive.

* **Band Switching Fix**

  * Fixed issues affecting band switching functionality.

---

## Firmware Diagram

![KZR Firmware Diagram](docs/diagram.png)


---

## Development Environment

### Visual Studio Code

The recommended development environment is **Visual Studio Code** with the PlatformIO IDE extension.

Download Visual Studio Code from:

https://code.visualstudio.com/

### PlatformIO IDE

1. Open Visual Studio Code.
2. Open the **Extensions** panel.
3. Search for **PlatformIO IDE**.
4. Install the PlatformIO IDE extension.

### Radio-Specific Platform

The UV-K6x firmware requires the CNT7-specific PlatformIO platform.

Open the **PlatformIO Core CLI** from:

**PlatformIO → Quick Access → Miscellaneous → PlatformIO Core CLI**

Then install the required platform:

```bash
pio pkg install -g -p https://github.com/cnt7/BAOFENG-UV-K6-Firmware
```

---

## Linux Setup

When developing on Linux, OpenOCD requires the appropriate udev rules for USB programming/debugging.

Copy the OpenOCD udev rules into `/etc/udev/rules.d/`:

```bash
sudo cp ~/.platformio/packages/tool-openocd-kd32/contrib/60-openocd.rules /etc/udev/rules.d/
```

Reload the udev rules:

```bash
sudo udevadm control --reload-rules
sudo udevadm trigger
```

Reconnect the programming/debugging hardware after applying the rules if necessary.

---

## Building the Firmware

1. Open the KZR Firmware project in Visual Studio Code.
2. Open the **PlatformIO** panel.
3. Select the appropriate firmware environment.
4. Click **Build**.

The firmware will be compiled and the resulting binary will be placed in the project's:

```text
./out/
```

directory.

---

## Uploading the Firmware

### Using the Baofeng Bootloader

The original Baofeng firmware can be uploaded using the `BFK6_Bootloader.exe` utility on Windows.

You will need:

* A Baofeng UV-K6x compatible programming cable
* A Windows computer
* `BFK6_Bootloader.exe`
* The compiled firmware binary

### Entering Firmware Update Mode

1. Power off the radio.
2. Connect the programming cable to the radio and computer.
3. Press and hold the **two orange side buttons**.
4. While holding both buttons, power on the radio.
5. The display should show:

```text
UPDATE
```

The radio is now in firmware update mode.

### Flashing the Firmware

1. Run `BFK6_Bootloader.exe`.
2. Click the `...` button.
3. Select the compiled firmware binary from the `./out/` directory.
4. Select the COM port used by the programming cable.
5. Click the large:

```text
Power on with side buttons pressed to Enter Upgrade
```

button.
6. Wait for the flashing process to complete before disconnecting or powering off the radio.

---

## Alternative Flashing Tool: BF-K6x-Flash

**BF-K6x-Flash** is an open-source command-line tool for flashing firmware to compatible Baofeng UV-K6x radios.

**Repository:** [BF-K6x-Flash on GitHub](https://github.com/sophiel-meow/BF-K6x-flash?utm_source=chatgpt.com)

### Installation

#### Linux

Install Rust and Cargo:

**Fedora:**

```bash
sudo dnf install rust cargo
```

**Debian/Ubuntu:**

```bash
sudo apt install rustc cargo
```

Clone the repository:

```bash
git clone https://github.com/sophiel-meow/BF-K6x-flash.git
cd BF-K6x-flash
```

Build the tool:

```bash
cargo build --release
```

The flashing tool will be located at:

```text
target/release/flash
```

### Flashing the Firmware

1. Connect the programming cable to the radio and computer.
2. Power off the radio.
3. Press and hold the **two orange side buttons**.
4. Power on the radio while holding both buttons.
5. The display should show:

```text
UPDATE
```

6. Find your programming cable's serial port:

```bash
ls /dev/ttyUSB*
```

For example:

```text
/dev/ttyUSB0
```

7. Flash the firmware:

```bash
./target/release/flash /path/to/firmware.bin /dev/ttyUSB0
```

For example:

```bash
./target/release/flash ./out/kzr-firmware.bin /dev/ttyUSB0
```

The default baud rate is **115200**.

You can also specify it manually:

```bash
./target/release/flash ./out/kzr-firmware.bin /dev/ttyUSB0 --baud 115200
```

Wait for the flashing process to finish before disconnecting or powering off the radio.

### Quick Start

For Linux, the complete process is:

```bash
git clone https://github.com/sophiel-meow/BF-K6x-flash.git
cd BF-K6x-flash
cargo build --release
./target/release/flash ./out/kzr-firmware.bin /dev/ttyUSB0
```

> **Note:** Replace `/dev/ttyUSB0` with the serial port assigned to your programming cable and replace `kzr-firmware.bin` with the actual firmware filename.


---

## Supported Radios

KZR Firmware is intended for compatible radios in the:

**Baofeng UV-K6x series**

Hardware compatibility may vary between different UV-K6x revisions. Always verify that the firmware image is intended for your specific radio before flashing.

---

## License

The original firmware source is released under the **BFPL-1.0** license.

See the [`LICENSE`](LICENSE) file for the complete license terms.

---

## Copyright

Original firmware:

**Copyright © 2024 Baofeng. All rights reserved.**

KZR Firmware modifications are provided according to the applicable terms of the original project license.

---

## Contributors

### Original Contributors

* **BD4VOW**
* **Starry Night Quintet**
* **CNT7**
* **DarkSoma**
* **OHMYTIME**
* **X**

### KZR Firmware Contributors

#### devKAIZER

Contributions to the KZR Firmware project:

* Single Watch UI
* Fix Type Mismatches
* Fix Broken Boot Menu
* Fix Broken DTMF Causing Hangs
* Fix Band Switching
* Roger Beep Volume and Tone Improvements
* Adjustable Microphone Gain
* RSSI Filtering and Squelch Hysteresis
* Spectrum Analyzer
* Persistent VFO Frequency-Step Settings

---

## Acknowledgements

Special thanks to the developers and contributors of the original Baofeng UV-K6x firmware source and the CNT7 project for providing the foundation for further firmware development.

KZR Firmware builds upon that work with additional fixes, interface improvements, and functionality changes for compatible UV-K6x radios.

---

## Disclaimer

Firmware modification and flashing carries a risk of making the radio temporarily or permanently unusable.

Always:

* Verify that the firmware is compatible with your radio.
* Keep a backup of your original firmware when possible.
* Do not disconnect the radio during the flashing process.
* Ensure the programming cable is securely connected.
* Use appropriate radio frequencies and configurations according to applicable regulations.

**FLASH AT YOUR OWN RISK**
