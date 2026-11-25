# PBVR - ECE 198 Wearable Rep Tracker

An Arduino prototype that counts seated leg extensions with a Grove ADXL335 accelerometer and displays the count on an OLED. Team PBVR: Alvern, Brandon, Ronnie, and Vinay.

## Hardware and wiring

- Arduino UNO R4 Minima (or UNO R3 with the code switch below).
- Grove ADXL335 analog accelerometer.
- Lab shield with prewired SSD1306 128x64 I2C OLED at address `0x3C`.
- Jumper wires and USB cable.

Disconnect power before wiring. Use the sensor's printed labels:

| ADXL335 | Arduino |
|---|---|
| VCC | 3.3V |
| GND | GND |
| X | A0 |
| Y | A1 |
| Z | A3 |

The shield's knob uses A2; keep sensor outputs off that pin. The OLED uses SDA/SCL (A4/A5) through the shield. The current counter reads only Y/A1. Attach the sensor securely to the shin near the ankle, keeping its position and orientation consistent with the recordings used to choose thresholds.

## Run the OLED counter

1. Open [RepTracker/RepTracker.ino](RepTracker/RepTracker.ino) in Arduino IDE. Keep its header files in the same folder.
2. Install **Adafruit GFX Library** and **Adafruit SSD1306** through Library Manager, accepting dependencies.
3. Set `USE_R4_12_BIT` to `1` for R4 Minima or `0` for R3. Select **UNO R4 Minima** or **Arduino Uno**, respectively, plus the connected port in IDE. Install the corresponding board package if missing.
4. Close serial loggers, upload, and briefly hold the leg in its lowered starting position.
5. Perform seated leg extensions. The OLED shows **REPS** and increments after an extension returns to the start. No teaching or trial commands are needed.

Reset the Arduino to clear the count, or send `r` through Serial Monitor at **115200 baud**. Serial output also reports each counted rep. Only one application can use a serial port at a time.

## How it counts

The thresholds were chosen from a recording with eight user-confirmed reps. After median and exponential filtering, Y must stay at or above **1550**, then at or below **1400**, then return to at least **1550** (R4 12-bit units). Crossings require a 100 ms dwell. A cycle must last at least 500 ms and return within 10 seconds. Two thresholds provide hysteresis to reduce double counts from noise.

On R4, readings are divided by four internally, so [YRepCounter.h](RepTracker/YRepCounter.h) uses equivalent thresholds of `350` and `387.5`. Sampling is nominally 20 Hz and the screen refreshes at 5 Hz. These are fixed thresholds; the device does not automatically learn or recalibrate.

Host replay counted eight reps in the threshold-selection recording and nine in a later recording, matching the user's observed counts. Another orientation produced movement mostly on Z and was missed by the Y-only rule. Random movements that follow the same sequence can count. This is a movement-counting prototype, not a validated assessment of exercise form, joint angle, or full versus partial repetitions.

## Collect raw data instead

Upload [RepBaselineLogger/RepBaselineLogger.ino](RepBaselineLogger/RepBaselineLogger.ino), checking its own board switch and pin constants, to record all three axes. Its current mapping is X=A3, Y=A1, Z=A0 (X/Z differ from the tracker wiring table above); follow the actual constants when wiring. Both sketches use Y=A1. This is a different sketch from the count-only tracker.

On Windows, close Serial Monitor/Plotter and launch either:

- [Start-COM5-Logger.cmd](RepBaselineLogger/Start-COM5-Logger.cmd) for COM5.
- [Start-COM6-Logger.cmd](RepBaselineLogger/Start-COM6-Logger.cmd) for COM6.

Wait for **Ready**, then press a command key in the logger window (no Enter needed):

| Key | Action |
|---|---|
| `r` | Start a rest trial |
| `g` | Start a full-rep trial |
| `p` | Start a partial-rep trial |
| `n` | Start a non-rep movement trial |
| `s` | Stop recording |
| `q` | Stop, save, and exit the Windows logger |

Files save under [RepBaselineLogger/captures](RepBaselineLogger/captures). Include board/ADC resolution, observed rep count, exercise, mounting, and orientation in trial notes. R3 10-bit and R4 12-bit raw values should not be compared directly. The CSV logger requires the baseline sketch; it cannot capture raw axes from the count-only tracker. More details are in the [baseline guide](RepBaselineLogger/README.md).

## Development and verification

The current detector is shared by the sketch and its desktop test. With a C++11 compiler, from the repository root:

```sh
g++ -std=c++11 -Wall -Wextra tests/rep_tracker/y_counter.cpp -o y_counter
./y_counter
./y_counter RepBaselineLogger/captures/readings-20261109-204841-037.csv
```

On Windows, name the executable `y_counter.exe` and run `./y_counter.exe`. Replay expects R4 12-bit baseline CSVs. Tests cover start-pose arming, counting on return, no repeat counts at rest, small excursions, isolated spikes, and timeout. Build the actual sketch in Arduino IDE and verify counts on hardware after changes.

The older `RepDetector.h` and `tests/rep_tracker/replay.cpp` retain an earlier teaching-based experiment; they are not the current counter. Desktop test sources stay outside Arduino sketch folders so Arduino IDE does not compile desktop-only headers such as `fstream`.

## Troubleshooting

- **Port access denied:** close Serial Monitor, Serial Plotter, and other programs using the selected port.
- **Zero readings saved:** verify port, board upload, and that the baseline sketch is running. The Windows logger enables DTR for R4 USB serial.
- **Y follows the knob:** verify Y is connected to A1, not A2, and re-upload the matching sketch.
- **Tracker remains at zero:** verify the board switch and sensor orientation. Use the baseline logger to check whether Y crosses both thresholds.
- **Unexpected counts:** secure loose wires and sensor mounting; the current rule cannot reject every non-exercise motion.

See the [tracker guide](RepTracker/README.md) and [data findings](RepTracker/DATA_FINDINGS.md) for implementation details and limitations.
