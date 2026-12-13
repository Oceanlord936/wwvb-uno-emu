# How WWVB works: my notes

Full rule table: [wwvb-format.md](wwvb-format.md)

## The big picture
- WWVB sends a 60 kHz tone. The tone itself carries no data. The data is in how the tone's **strength** changes.
- **1 symbol per second.** At the start of each second the power drops. How long it stays low is the symbol:
  - `0` = low for 0.2 s
  - `1` = low for 0.5 s
  - `M` (marker) = low for 0.8 s
- **One frame = 60 seconds = 60 symbols**, and a new frame starts every minute.
- The moment the **first M of a frame starts** is exactly second 0 of the minute (hh:mm:00).
- There are **7 markers**: seconds 0, 9, 19, 29, 39, 49, 59. 59 followed by 0 gives two Ms in a row, which is how the watch finds the start of a frame.
- Everything is in **UTC**. The watch adds the Montreal offset itself.
- No seconds are sent. The watch gets the seconds from the timing of the pulses.

## The one rule for numbers
Each **decimal digit** is converted to **binary on its own** (this is called BCD) and put into its own seconds.
I don't need to think about "weights": I take the digit and convert it to binary.

Each digit only gets as many bits as its largest value needs:
- a digit that is 0–9 needs **4 bits**
- the tens digit of a minute (0–5) fits in **3 bits** (3 bits go up to 7)
- the tens digit of an hour (0–2) and the hundreds digit of a day (0–3) fit in **2 bits**

## Row by row
| Row | Seconds | What I put there |
|---|---|---|
| 1 | 0 | M |
| | 1–3 | minute, tens digit (3 bits) |
| | 4 | 0 |
| | 5–8 | minute, ones digit (4 bits) |
| | 9 | M |
| 2 | 10–11 | 0 |
| | 12–13 | hour, tens digit (2 bits). 24-hour format, so 0, 1 or 2 |
| | 14 | 0 |
| | 15–18 | hour, ones digit (4 bits) |
| | 19 | M |
| 3 | 20–21 | 0 |
| | 22–23 | day of year, hundreds digit (2 bits). Day is 1–366 |
| | 24 | 0 |
| | 25–28 | day of year, tens digit (4 bits) |
| | 29 | M |
| 4 | 30–33 | day of year, ones digit (4 bits). The day doesn't fit in row 3, so it continues here |
| | 34–35 | 0 |
| | 36–38 | DUT1 sign. The watch ignores it, but I still have to send something: **fixed `1 0 1`** |
| | 39 | M |
| 5 | 40–43 | DUT1 amount. **Fixed `0 0 0 0`** |
| | 44 | 0 |
| | 45–48 | year, tens digit (4 bits). Only 2 digits of the year are sent (2026 → 26); the watch assumes 20XX |
| | 49 | M |
| 6 | 50–53 | year, ones digit (4 bits) |
| | 54 | 0 |
| | 55 | leap year: 1 if this year has Feb 29. **I calculate it** |
| | 56 | leap second warning: **fixed 0** |
| | 57–58 | DST: **00 for now** |
| | 59 | M |

## DST bits (57, 58)
Bit 57 = is DST on at the **end** of today (UTC)? Bit 58 = was DST on at the **start** of today (UTC)?
- `00` not in effect (winter), `11` in effect (summer)
- `10` DST **starts** today, `01` DST **ends** today
- 10 and 01 are sent all day long on the switching day, but it's a **UTC** day: for Montreal, 7 p.m. to 7 p.m. (8 p.m. in summer).
- The watch itself makes the change at 2 a.m. local time.
- On my Casio: with DST set to **AUTO** the watch uses these bits. With **ON/OFF** it ignores them.
  **My first tests:** watch DST set to OFF, simulator always sends 00. Calculating DST is a later feature.

## What my simulator has to do
- **Calculate:** minute, hour, day of year, year (digits to binary), leap year bit.
- **Fixed:** markers, unused bits = 0, DUT1 = `1 0 1` + `0 0 0 0`, leap second = 0, DST = 00 (for now).
- **Get exactly right:** carrier frequency, pulse lengths (0.2 / 0.5 / 0.8 s), each pulse starting on the second, and consecutive frames that agree (minute + 1).

## How the watch syncs
1. Waits for two Ms in a row: a frame starts.
2. Collects all 60 symbols. There is no error correction, so one bad symbol means the frame is thrown away.
3. Checks the markers and that the values are possible. Usually waits for a second frame that agrees.
4. Sets the time at the start of the **next** frame: decoded minute + 1, at :00.
5. Works out the month and day from the day of year plus the leap year bit, then adds the time zone and DST.
