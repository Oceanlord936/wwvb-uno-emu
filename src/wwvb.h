
//  include guard. 
//It makes sure the header's contents are only processed once per .c file, 
//even if it gets included more than once.
#ifndef WWVB_H
#define WWVB_H

// Lets C++ code (the Arduino sketch) call these C functions: no C++ name mangling.
#ifdef __cplusplus
extern "C" {
#endif

void wwvb_encode(int year, int day_of_year, int hour, int minute, int dst, char frame[61]);
int day_of_year(int year, int month, int day);

#ifdef __cplusplus
}
#endif

#endif

// Why it matters: later you might have tx.h that includes wwvb.h, 
//and main.c that includes both tx.h and wwvb.h. Without the guard, 
//wwvb.h would be pasted in twice. For prototypes that's harmless, 
//but for types like struct definitions it's a "redefinition" error.