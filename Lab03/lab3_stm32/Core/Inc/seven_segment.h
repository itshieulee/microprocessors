#ifndef INC_SEVEN_SEGMENT_H_
#define INC_SEVEN_SEGMENT_H_

#include "main.h"

extern int fourDigitBuffer[4];
void updateDigitBuffer(int duration1, int duration2);
void display_num(int number);
void display_4_digit(int index, int number);
void fsm_change_digit(void);

#endif
