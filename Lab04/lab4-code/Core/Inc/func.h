#ifndef INC_FUNC_H_
#define INC_FUNC_H_

#include "main.h"
#include "lab4_demo.h"

/* Active-low LEDs: RESET = on, SET = off. */

static inline void turnREDLED(void)
{
    HAL_GPIO_TogglePin(red_led_GPIO_Port, red_led_Pin);
    Demo_Log('1');
}

static inline void turnYELLOWLED(void)
{
    HAL_GPIO_TogglePin(yellow_led_GPIO_Port, yellow_led_Pin);
    Demo_Log('2');
}

static inline void turnGREENLED(void)
{
    HAL_GPIO_TogglePin(green_led_GPIO_Port, green_led_Pin);
    Demo_Log('3');
}

static inline void turnRED(void)
{
    HAL_GPIO_TogglePin(red2_led_GPIO_Port, red2_led_Pin);
    Demo_Log('4');
}

static inline void turnGreen(void)
{
    HAL_GPIO_TogglePin(green2_led_GPIO_Port, green2_led_Pin);
    Demo_Log('5');
}

#endif
