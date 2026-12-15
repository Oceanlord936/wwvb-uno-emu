#include <stdio.h>
#include <string.h>
#include "wwvb.h"

static int failures = 0;

// Encodes one time and compares the frame with the expected string

static void check(const char *name, int year, int yday, int hour, int min, int dst,
                  const char *expected) {
    char frame[61];

    wwvb_encode(year, yday, hour, min, dst, frame);
    
    if (strcmp(frame, expected) != 0) {
        printf("FAIL %s\n  got:      %s\n  expected: %s\n", name, frame, expected);
        failures++;
    }
}

static void check_doy(int y, int m, int d, int expected) {
    int got = day_of_year(y, m, d);
    if (got != expected) {
        printf("FAIL day_of_year(%d-%02d-%02d): got %d, expected %d\n", y, m, d, got, expected);
        failures++;
    }
}

// Runs all checks; the exit code tells CTest whether the tests passed.
int main(void) {
    check("reference 2008-066 07:30", 2008, 66, 7, 30, 0,
          "M01100000M000000111M000000110M011000101M000000000M100001000M");
    check("2026-348 22:50", 2026, 348, 22, 50, 0,
          "M10100000M001000010M001100100M100000101M000000010M011000000M");


    check_doy(2026, 1, 1, 1);
    check_doy(2026, 12, 14, 348);
    check_doy(2026, 12, 31, 365);
    check_doy(2028, 3, 1, 61);
    check_doy(2028, 12, 31, 366);
    check_doy(2028, 2, 29, 60);   // the leap day itself
    check_doy(2026, 3, 1, 60);    // non leap year: no shift

    return failures == 0 ? 0 : 1;
}