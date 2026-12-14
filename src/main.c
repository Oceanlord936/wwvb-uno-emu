#include <stdio.h>
#include <time.h>
#include <unistd.h>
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
*/


// Prints the current WWVB symbol once per second (laptop stand-in for the transmitter)

int main (void) {
    char frame[61];

    
    while(true){
        time_t now = time(NULL);   

        struct tm *t = gmtime(&now);  // gmtime() return a pointer 

        int year = t->tm_year + 1900; // start from 1900
        int day_of_year = t->tm_yday +  1; // start from 0 so +1 
        int hour = t->tm_hour;
        int minute = t->tm_min;
        int dst = 0 ; 

        int sec = t->tm_sec;

        
        wwvb_encode( year,  day_of_year,  hour,  minute,  dst,  frame);

           

        printf("%02d:%02d:%02d  %c\n" , hour ,  minute , sec , frame[sec]);
       
        sleep(1);

    }




    return 0;
}
