# WWVB time code: the rules (amplitude modulation)

Source: Wikipedia, "WWVB". **Still to do:** check against NIST's "WWVB Time Code Format" page, which is the official standard.

## Signal
- Carrier: **60 kHz**, from Fort Collins, Colorado.
- Data rate: **1 symbol per second, 60 symbols per frame, one frame per minute.**
- At the **start of every UTC second** the carrier power drops by **17 dB** and comes back after:

| Symbol | Low for |
|---|---|
| `0` | 0.2 s |
| `1` | 0.5 s |
| `M` (marker) | 0.8 s |

## Timing
- **The start of the drop for second 0 (the first marker) is exactly hh:mm:00.000.** This edge is the "on-time marker".
- A frame carries the time **as of the start of that minute**, in **UTC**. A frame starting at 07:30:00 says 07:30.
- Seconds are not in the data. They come from the position of each pulse in the frame.
- **Markers:** 7 per frame, at seconds **0, 9, 19, 29, 39, 49, 59**. Seconds 59 and 0 are two markers in a row, which is how a receiver finds the start of a frame.

## Frame layout
All numbers are **BCD**: each decimal digit is coded in binary on its own.

| Seconds | Field | Weights |
|---|---|---|
| 0 | Marker (frame reference) | |
| 1, 2, 3 · 5, 6, 7, 8 | Minute (00–59) | 40 20 10 · 8 4 2 1 |
| 9 | Marker P1 | |
| 12, 13 · 15, 16, 17, 18 | Hour (00–23) | 20 10 · 8 4 2 1 |
| 19 | Marker P2 | |
| 22, 23 · 25, 26, 27, 28 · 30, 31, 32, 33 | Day of year (1–366) | 200 100 · 80 40 20 10 · 8 4 2 1 |
| 29 | Marker P3 | |
| 36, 37, 38 | DUT1 sign | 36 and 38 = plus, 37 = minus |
| 39 | Marker P4 | |
| 40, 41, 42, 43 | DUT1 value (0.0–0.9 s) | 0.8 0.4 0.2 0.1 |
| 45, 46, 47, 48 · 50, 51, 52, 53 | Year (00–99) | 80 40 20 10 · 8 4 2 1 |
| 49 | Marker P5 | |
| 55 | Leap year indicator | 1 = this year has Feb 29 |
| 56 | Leap second warning | 1 = leap second at the end of this month |
| 57, 58 | DST status | see below |
| 59 | Marker P0 | |
| 4, 10, 11, 14, 20, 21, 24, 34, 35, 44, 54 | Unused | **always 0** (11 bits) |

### DST bits (57, 58)
| 57 | 58 | Meaning |
|---|---|---|
| 0 | 0 | DST not in effect |
| 1 | 0 | DST starts today |
| 1 | 1 | DST in effect |
| 0 | 1 | DST ends today |

Bit 57 = DST in effect at 24:00 UTC today. Bit 58 = DST was in effect at 00:00 UTC today. They change once a day, in the minute starting at 00:00 UTC.

## What the receiver (the watch) does
- Finds two markers in a row (59 then 0), which mark the start of a frame.
- Collects all 60 symbols. There is **no checksum or parity**, so a single bad symbol ruins the frame.
- Checks the frame: markers in place, valid BCD digits, values in range. Usually waits for a second frame that agrees (minute + 1).
- Sets its time at the **next frame's on-time edge**, to the decoded minute + 1, at :00.
- Works out the month and day from the day of year plus the leap year bit, and the weekday from the date.
- Converts to local time using the **home city** offset plus the DST bits.

## Reference test vector (Wikipedia example)
07:30 UTC · day 66 (March 6) · year 08 · leap year · DST 00 · no leap second · DUT1 = −0.3 s

```
sec  0- 9:  M 0 1 1 0 0 0 0 0 M     minute 30
sec 10-19:  0 0 0 0 0 0 1 1 1 M     hour 7
sec 20-29:  0 0 0 0 0 0 1 1 0 M     day: 60 ...
sec 30-39:  0 1 1 0 0 0 0 1 0 M     ... + 6 = 66 · DUT1 minus (37)
sec 40-49:  0 0 1 1 0 0 0 0 0 M     DUT1 0.3 · year tens 0
sec 50-59:  1 0 0 0 0 1 0 0 0 M     year ones 8 · leap year 1 · DST 00
```
As one string: `M01100000M000000111M000000110M011000010M001100000M100001000M`

The encoder's first unit test: this input must give exactly this string.
