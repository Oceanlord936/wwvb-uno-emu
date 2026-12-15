# Firmware (Arduino Uno R3 + DS3231)

PlatformIO project for the WWVB transmitter. The working copy used for uploads is
`D:\arduino\blink-test` on Windows; this folder is the copy kept in git.

- `src/main.cpp`: reads the DS3231, encodes the frame, sends LOW/HIGH pulses on the carrier
- `lib/wwvb/`: **copy** of `../src/wwvb.c` and `wwvb.h` (the tested encoder)
- `tools/set_rtc.py`: the "Set RTC" task; sets the DS3231 from time.nrc.ca (NTP)

Wiring: DS3231 VCC→5V, GND→GND, SDA→A4, SCL→A5, SQW→D2.
Antenna: pin 9 → 220–330 Ω → wire loop (5–20 turns) → GND.

**Keeping copies in sync:** after changing the encoder in `../src`, run its tests, then copy
`wwvb.c` and `wwvb.h` into `lib/wwvb/` here and into the Windows working copy.
After changing firmware in the Windows copy, copy it back here before committing.
