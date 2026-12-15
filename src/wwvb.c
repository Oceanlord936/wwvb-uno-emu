#include "wwvb.h"

static const char *bin[] = {
        "0000", "0001", "0010", "0011", "0100",
        "0101", "0110", "0111", "1000", "1001"
    };

static const char *DUT1Sig= "101" ;
static const char *DUT1Amout= "0000" ;

static const char *dstBits[] = { "00", "10", "11", "01" };   // index = state 0–3


// Returns 1 if year is a leap year (valid 2000–2099). Only used in this file.
static int isLeap(int year){
    year = year - 2000;
    if(year % 4 == 0 ){
        return 1;
    }

    return 0 ;
}

int day_of_year(int year, int month, int day) {
    static const int days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    static const int days_in_month_leap[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    
    int sum = 0 ; 
    if(isLeap(year)){ 
        // -1 as for a month only inlcude the ones before it 
        for(int i = 0 ; i < month -1 ; i ++){

            sum += days_in_month_leap[i]; 
        }
    }
    else {
        for(int i = 0 ; i < month - 1; i ++){

            sum += days_in_month[i]; 
        } 
    }
    return sum + day ; 
}


void wwvb_encode(int year, int day_of_year, int hour, int minute, int dst, char frame[61]){
    for (int i = 0; i < 60; i++) frame[i] = '0';


    frame[0] = 'M';
    frame[9] = 'M';
    frame[19] = 'M';
    frame[29] = 'M';
    frame[39] = 'M';
    frame[49] = 'M';
    frame[59] = 'M';
    frame[60] = '\0';

    frame[55] = isLeap(year) ? '1' : '0';
    frame[56] = '0';

    frame[57] = dstBits[dst][0];
    frame[58] = dstBits[dst][1];

    int minTens = minute / 10 ;
    int minOnes = minute % 10 ;

    int hourTens = hour /10 ;
    int hourOnes = hour %10;

    int day_of_yearH = day_of_year / 100;
    int day_of_yearT = (day_of_year / 10) % 10;
    int day_of_yearO = day_of_year % 10;

    int yearTens = (year - 2000) / 10 ;
    int yearOnes = (year - 2000) %10 ;


    const char *binMinTens = bin[minTens] +1; // only 3 bits
    const char *binMinOnes = bin[minOnes];

    const char *binHourTens = bin[hourTens] +2; // only 2 bits
    const char *binHourOnes = bin[hourOnes] ;

    const char *binDayH = bin[day_of_yearH] + 2 ; //only 2 bits
    const char *binDayT = bin[day_of_yearT] ;
    const char *binDayO = bin[day_of_yearO]  ;

    const char *binYearTens = bin[yearTens];
    const char *binYearOnes = bin[yearOnes];


    for(int i = 0 ; i < 3 ; i++){

        frame[i + 1] = binMinTens[i] ;
    }

    for(int i = 0 ; i <4 ; i++){

        frame[i + 5] = binMinOnes[i] ;
    }

    for(int i = 0 ; i < 2 ; i++){
        frame[i +12] = binHourTens[i];

    }

    for(int i = 0 ; i < 4 ; i++){
        frame[i+ 15] = binHourOnes[i];
    }

    for(int i = 0 ; i < 2 ; i++){

        frame[i+ 22] = binDayH[i];
    }

    for(int i = 0 ; i < 4 ; i++){

        frame[i+ 25] = binDayT[i];
    }

    for(int i = 0 ; i < 4 ; i++){

        frame[i+ 30] = binDayO[i];
    }

    for(int i = 0 ; i < 3 ; i++){
        frame [i+36] = DUT1Sig[i];
    }

    for(int i = 0 ; i < 4 ; i++){
        frame [i+40] = DUT1Amout[i];
    }

    for(int i = 0 ; i < 4 ; i++){

        frame [ i+ 45] = binYearTens[i];
    }

    for(int i = 0 ; i < 4 ; i++){

        frame [ i+ 50] = binYearOnes[i];
    }

}
