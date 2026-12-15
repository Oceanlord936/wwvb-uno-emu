# Plan: transmit only when the watches listen

## Goal
Casio watches try automatic reception at night, at **00:00, 01:00, 02:00, 03:00, 04:00 and 05:00
local time** (Montreal), and stop for the night after one success. The transmitter only needs to
send around those times; the rest of the day the carrier stays off.

## Rule
- Transmit from **2 minutes before** each of those hours until **15 minutes after**:
  23:58–00:15, 00:58–01:15, … , 04:58–05:15 local.
- The 2 minutes early make sure a full frame is already running when the watch starts listening.
- Outside the windows: carrier off. The loop still runs every second (RTC read, serial, LED),
  so timing and the Set RTC command keep working.

## The catch: the RTC is UTC, the schedule is local
- Montreal = UTC−5 in winter (EST), UTC−4 during DST (EDT).
- Local midnight = 05:00 UTC in winter, 04:00 UTC in summer.
- DST rule (Canada/US): starts the 2nd Sunday of March, ends the 1st Sunday of November, at 02:00 local.

## Steps
Each step is pure C in `src/wwvb.c` with tests in `test/` first, then copied to the firmware.

1. **`should_transmit(utc_hour, minute, utc_offset)`**: returns 1 inside a window.
   - Convert to local: `local_hour = (utc_hour + utc_offset + 24) % 24`.
   - Watch out for 23:58–23:59 local: it belongs to the 00:00 window.
   - Start with a fixed offset of −5 (winter).
   - Tests: 04:57 UTC → 0, 04:58 → 1, 05:15 → 1, 05:16 → 0, 09:58 → 1 (04:58 local), 10:16 → 0, 12:00 → 0.

2. **`day_of_week(year, month, day)`**: 0 = Sunday … 6 = Saturday (e.g. Sakamoto's method).
   - Tests: 2026-12-15 → 2 (Tuesday), 2027-03-14 → 0 (Sunday).

3. **`dst_state(year, month, day)`**: 0 = off, 1 = starts today, 2 = on, 3 = ends today
   (the same 0–3 the encoder already takes for bits 57–58).
   - 2nd Sunday of March = starts; 1st Sunday of November = ends.
   - Tests: 2027-03-13 → 0, 2027-03-14 → 1, 2027-07-01 → 2, 2027-11-07 → 3, 2027-11-08 → 0.

4. **Offset from DST**: −4 when DST is on, −5 otherwise, passed to `should_transmit`.
   Bonus: pass `dst_state` to `wwvb_encode` too, so watches can use DST **AUTO**.

5. **Firmware**: in `loop()`, only call `carrier_low()`/`carrier_high()` when `should_transmit`
   says so; otherwise keep pin 9 silent. Print `TX` / `idle` in the serial line.

6. **Verify**: Set RTC, then type a fake time just before a window
   (e.g. `T 2026 12 16 04 57 30` = 23:57:30 local) and watch the carrier switch on at :58 and off at :16.
   Then Set RTC again and check a real overnight sync the next morning.

## Done when
- All new tests pass on the laptop.
- The serial output shows `TX` only inside the windows.
- A watch syncs on its own overnight, with the transmitter idle during the day.
