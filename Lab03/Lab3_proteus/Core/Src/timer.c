#include "timer.h"

int counterLightBuffer[3] = {5, 2, 3};
volatile int flag[5] = {0};
volatile int counterTime[5] = {0};
static unsigned int overshoot_ms[5];

static void set_timer(unsigned int timer, int duration)
{
    uint32_t interrupt_mask = __get_PRIMASK();
    __disable_irq();
    counterTime[timer] = duration > 0 ? duration - (int)overshoot_ms[timer] : 0;
    overshoot_ms[timer] = 0;
    flag[timer] = counterTime[timer] <= 0;
    __set_PRIMASK(interrupt_mask);
}

void setTimer1(int duration) { set_timer(0, duration); }
void setTimer_blinkly(int duration) { set_timer(1, duration); }
void setTimer_change_digit(int duration) { set_timer(2, duration); }
void setTimer_increasing_num(int duration) { set_timer(4, duration); }

int timer_take_flag(unsigned int timer)
{
    uint32_t interrupt_mask;
    int expired;
    if (timer >= 5U) return 0;
    interrupt_mask = __get_PRIMASK();
    __disable_irq();
    expired = flag[timer];
    flag[timer] = 0;
    __set_PRIMASK(interrupt_mask);
    return expired;
}

void timerRun(void)
{
    unsigned int i;
    for (i = 0; i < 5U; ++i) {
        if (counterTime[i] > 0) {
            if (counterTime[i] <= (int)TIMER_TICK_MS) {
                overshoot_ms[i] = TIMER_TICK_MS - (unsigned int)counterTime[i];
                counterTime[i] = 0;
                flag[i] = 1;
            } else {
                counterTime[i] -= (int)TIMER_TICK_MS;
            }
        }
    }
}
