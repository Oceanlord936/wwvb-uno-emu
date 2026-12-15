# wwvb-sim

A small WWVB time-signal transmitter that sets radio-controlled ("atomic") watches.

WWVB is the 60 kHz time station run by NIST in Colorado. Its signal is weak or absent in
much of Canada, so radio-controlled watches here often never sync. This project builds a
low-power transmitter that sends the same time code from a few centimetres away.

**Result:** two Casio watches that get no WWVB reception at home synced at full signal
strength (L3). See [docs/watch-tests.md](docs/watch-tests.md).

## How it works
```
NRC Canada NTP ──(Set RTC, once)──► DS3231 RTC ──I2C──► Arduino Uno ──pin 9──► wire loop ──► watch
                                        │                   ▲
                                        └── SQW 1 Hz ── D2 ─┘  (starts each second)
```
- **Encoder (C):** turns a UTC time into the 60-symbol WWVB frame: minute, hour, day of year,
  year, leap-year and DST bits in BCD, plus the 7 position markers.
- **Timing:** the DS3231's 1 Hz output triggers an interrupt at the start of every second.
  The Arduino then drops the carrier for 0.2 s (`0`), 0.5 s (`1`) or 0.8 s (marker).
- **Carrier:** the Uno cannot divide 16 MHz down to exactly 60 kHz, so Timer1 makes an exact
  20 kHz square wave. Its 3rd harmonic is exactly 60 kHz, which is what the watch tunes to.
- **Clock setting:** a "Set RTC" PlatformIO task asks `time.nrc.ca` (National Research
  Council Canada) for the time over NTP and sets the DS3231 on a second boundary.

The format rules are written up in [docs/wwvb-format.md](docs/wwvb-format.md).

## Hardware
- Arduino Uno R3
- DS3231 RTC module (charging resistor removed, CR2032 backup cell)
- 220–330 Ω resistor and a few turns of insulated wire

| DS3231 | Uno |  | Antenna |
|---|---|---|---|
| VCC → 5V, GND → GND | SDA → A4, SCL → A5 | SQW → D2 | pin 9 → resistor → loop → GND |

The loop is a near-field antenna: the signal is only usable within a few centimetres.

## Layout
| Path | Contents |
|---|---|
| `src/` | Encoder (`wwvb.c`, `wwvb.h`) and a laptop version of the transmitter that prints the pulses |
| `test/` | Unit tests for the encoder and `day_of_year` (CTest) |
| `tools/ntp_time.c` | Asks an NTP server (default `time.nrc.ca`) for UTC and prints this computer's clock offset |
| `firmware/` | PlatformIO project for the Uno; see [firmware/README.md](firmware/README.md) |
| `docs/` | WWVB format notes and watch test results |

## Build and test (laptop, Linux/WSL)
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/wwvb        # prints LOW/HIGH pulses for the current UTC time
./build/ntp_time    # official time from NRC Canada
```

## Firmware
Open `firmware/` in VS Code with PlatformIO, then **Upload**. With the Serial Monitor
closed, run **PROJECT TASKS → uno → Custom → Set RTC** to set the clock.

## Status and next steps
- [x] Encoder with tests
- [x] Accurate timing from the DS3231 1 Hz output
- [x] 60 kHz via the 3rd harmonic; two watches synced
- [ ] Calculate DST, so watches can use DST AUTO
- [ ] Test more watch models
