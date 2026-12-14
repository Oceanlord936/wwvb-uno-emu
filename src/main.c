#include <stdio.h>

#include "wwvb.h"

// Encodes the reference time (07:30, day 66, 2008) and prints the frame.
int main (void) {
    char frame[61];
    wwvb_encode(2008, 66, 7, 30, 0, frame);
    printf("%s\n", frame);
    return 0;
}
