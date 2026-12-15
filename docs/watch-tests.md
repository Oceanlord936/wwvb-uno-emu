# Watch tests

Transmitter: Arduino Uno R3, DS3231 RTC (set from NRC Canada NTP), 20 kHz square wave on pin 9
(3rd harmonic = 60 kHz) through a resistor and a wire loop. Watch placed against the loop,
manual reception, home city Toronto/New York, DST setting OFF.

Location: Canada, where these watches normally get no WWVB reception.

| Date | Watch | Result | Signal | Time to sync | Notes |
|---|---|---|---|---|---|
| 2026-12-15 | Casio MTG-M900 | ✅ synced | L3 | ~5 min | |
| 2026-12-15 | Casio G-Shock GW-6900 | ✅ synced | L3 | ~8 min | |
