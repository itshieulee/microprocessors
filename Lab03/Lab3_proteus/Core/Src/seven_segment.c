#include "seven_segment.h"
#include "timer.h"

int fourDigitBuffer[4] = {0};
static unsigned int index_digit;

void display_num(int number)
{
    static const uint8_t segments[10] = {
        0x3f, 0x06, 0x5b, 0x4f, 0x66,
        0x6d, 0x7d, 0x07, 0x7f, 0x6f
    };
    static const uint16_t pins[7] = {
        a_Pin, b_Pin, c_Pin, d_Pin, e_Pin, f_Pin, g_Pin
    };
    uint8_t pattern = (number >= 0 && number <= 9) ? segments[number] : 0U;
    unsigned int i;
    for (i = 0; i < 7U; ++i) {
        HAL_GPIO_WritePin(GPIOB, pins[i],
            (pattern & (1U << i)) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    }
}

void display_4_digit(int index, int number)
{
    static const uint16_t digits[4] = {dig1_Pin, dig2_Pin, dig3_Pin, dig4_Pin};
    HAL_GPIO_WritePin(GPIOA, dig1_Pin | dig2_Pin | dig3_Pin | dig4_Pin, GPIO_PIN_RESET);
    if (index < 0 || index >= 4) return;
    /* Update cathodes while every digit is disabled to prevent ghosting. */
    display_num(number);
    HAL_GPIO_WritePin(GPIOA, digits[index], GPIO_PIN_SET);
}

void updateDigitBuffer(int duration1, int duration2)
{
    if (duration1 < 0) duration1 = 0;
    if (duration1 > 99) duration1 = 99;
    if (duration2 < 0) duration2 = 0;
    if (duration2 > 99) duration2 = 99;
    fourDigitBuffer[0] = 0;
    while (duration1 >= 10) {
        duration1 -= 10;
        ++fourDigitBuffer[0];
    }
    fourDigitBuffer[1] = duration1;
    fourDigitBuffer[2] = 0;
    while (duration2 >= 10) {
        duration2 -= 10;
        ++fourDigitBuffer[2];
    }
    fourDigitBuffer[3] = duration2;
}

void fsm_change_digit(void)
{
    if (timer_take_flag(2)) {
        display_4_digit((int)index_digit, fourDigitBuffer[index_digit]);
        index_digit = (index_digit + 1U) % 4U;
        setTimer_change_digit(10);
    }
}
