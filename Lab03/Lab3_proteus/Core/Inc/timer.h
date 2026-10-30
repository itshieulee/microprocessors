#ifndef INC_TIMER_H_
#define INC_TIMER_H_

#include "main.h"

/* All public timer durations are milliseconds. */
#ifndef TIMER_TICK_MS
#define TIMER_TICK_MS 10U
#endif

extern int counterLightBuffer[3];
extern volatile int flag[5];
extern volatile int counterTime[5];

void setTimer1(int duration);
void setTimer_blinkly(int duration);
void setTimer_increasing_num(int duration);
void setTimer_change_digit(int duration);
int timer_take_flag(unsigned int timer);
void timerRun(void);

#endif
