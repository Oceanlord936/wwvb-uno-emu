# wwvb-uno-emu

A low-power WWVB transmitter that sets radio-controlled watches where the real 60 kHz
signal from Colorado doesn't reach (here: Canada).

**Result:** Casio MTG-M900 and GW-6900 both synced at full signal (L3). [Test log](docs/watch-tests.md)

![Arduino Uno and DS3231 on a breadboard, the coil antenna, and the two Casio watches](docs/images/setup.png)

## How it works
- A C encoder turns UTC time into the 60-second WWVB frame ([format notes](docs/wwvb-format.md)).
- An Arduino Uno reads a DS3231 RTC; its 1 Hz output starts each second.
- Timer1 makes a 20 kHz square wave on pin 9. Its 3rd harmonic, exactly 60 kHz, drives a wire loop next to the watch.
- The RTC is set from NRC Canada's NTP server (`time.nrc.ca`).

## Build
Laptop (encoder, tests, NTP tool):
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build
```
Arduino: open `firmware/` with PlatformIO and upload. Wiring is in [firmware/README.md](firmware/README.md).
