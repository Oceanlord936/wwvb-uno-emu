#include <stdio.h>
#include <time.h>
#include <stdbool.h>

#include "wwvb.h"

/* looks like this
struct tm {
    int tm_sec;    // 0–60
    int tm_min;    // 0–59
    int tm_hour;   // 0–23
    int tm_mday;   // day of month, 1–31
    int tm_mon;    // month, 0–11   (0 = January!)
    int tm_year;   // years since 1900
    int tm_wday;   // weekday, 0–6  (0 = Sunday)
    int tm_yday;   // day of year, 0–365
    int tm_isdst;  // DST flag (not useful in UTC)
};

struct timespec {
    time_t tv_sec;    // whole seconds
    long   tv_nsec;   // nanoseconds, 0 – 999,999,999
};
*/


// Sleeps until the start of the next whole second and returns that second (Unix time).
static time_t wait_next_second(void){
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);          // fill in now

    struct timespec wait;
    wait.tv_sec = 0;
    wait.tv_nsec = 1000000000L - now.tv_nsec;     // what is left of this second
    nanosleep(&wait, NULL);

    return now.tv_sec + 1;                        // the second we just woke up at
}

// Sleeps for ms milliseconds.
static void sleep_ms(int ms) {
    struct timespec wait = { ms / 1000, (ms % 1000) * 1000000L };
    nanosleep(&wait, NULL);
}

// Prints the current UTC time with milliseconds, followed by label.
static void print_now(const char *label) {
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);

    struct tm t;
    gmtime_r(&now.tv_sec, &t);                    // fills our own struct (no pointer to a shared one)

    printf("%02d:%02d:%02d.%03ld  %s\n",
           t.tm_hour, t.tm_min, t.tm_sec, now.tv_nsec / 1000000, label);
}

// Laptop stand-ins for the transmitter. On the Arduino these switch the carrier pin.
static void carrier_low(void)  { print_now("LOW"); }
static void carrier_high(void) { print_now("HIGH"); }

// Returns how long the carrier stays low for this symbol, in ms.
static int low_ms(char symbol) {
    switch (symbol) {
        case '0': return 200;
        case '1': return 500;
        case 'M': return 800;
        default:  return 0;
    }
}


// Transmits the current UTC time as WWVB pulses, printed on the laptop.
int main (void) {
    char frame[61];

    while(true){
        time_t now = wait_next_second();   // the second that just started (time() can lag a few ms)

        struct tm *t = gmtime(&now);  // gmtime() return a pointer

        int year = t->tm_year + 1900; // start from 1900
        int day_of_year = t->tm_yday +  1; // start from 0 so +1
        int hour = t->tm_hour;
        int minute = t->tm_min;
        int dst = 0 ;

        int sec = t->tm_sec;

        wwvb_encode( year,  day_of_year,  hour,  minute,  dst,  frame);

        char symbol = frame[sec];

        carrier_low();                // start of the second: power drops
        printf("              symbol %c\n", symbol);
        sleep_ms(low_ms(symbol));     // 200 / 500 / 800 ms
        carrier_high();               // power back up for the rest of the second
    }

    return 0;
}
