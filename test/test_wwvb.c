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

// Runs all checks; the exit code tells CTest whether the tests passed.
int main(void) {
    check("reference 2008-066 07:30", 2008, 66, 7, 30, 0,
          "M01100000M000000111M000000110M011000101M000000000M100001000M");
    check("2026-348 22:50", 2026, 348, 22, 50, 0,
          "M10100000M001000010M001100100M100000101M000000010M011000000M");
    return failures == 0 ? 0 : 1;
}