#include "traffic_light.h"
#include "timer.h"
#include "seven_segment.h"

static unsigned int state;
static int elapsed_seconds;

int traffic_config_valid(void)
{
    unsigned int i;
    for (i = 0; i < 3U; ++i) {
        if (counterLightBuffer[i] < 1 || counterLightBuffer[i] > 99) return 0;
    }
    return counterLightBuffer[0] == counterLightBuffer[1] + counterLightBuffer[2];
}

void reset_state(void)
{
    state = 0;
    elapsed_seconds = 0;
    setTimer1(1000);
}

void fsm_traffic_light(void)
{
    static const uint16_t phase_lights[4] = {
        red1_Pin | green2_Pin, red1_Pin | yellow2_Pin,
        green1_Pin | red2_Pin, yellow1_Pin | red2_Pin
    };
    int phase_duration;
    int first_remaining;
    int second_remaining;
    const uint16_t all_lights = red1_Pin | red2_Pin | yellow1_Pin |
                                yellow2_Pin | green1_Pin | green2_Pin;

    if (!traffic_config_valid()) {
        HAL_GPIO_WritePin(GPIOB, all_lights & ~(red1_Pin | red2_Pin), GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, red1_Pin | red2_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(Debug_GPIO_Port, Debug_Pin, GPIO_PIN_SET);
        updateDigitBuffer(0, 0);
        return;
    }
    HAL_GPIO_WritePin(Debug_GPIO_Port, Debug_Pin, GPIO_PIN_RESET);
    if (timer_take_flag(0)) {
        ++elapsed_seconds;
        phase_duration = counterLightBuffer[(state & 1U) ? 1 : 2];
        if (elapsed_seconds >= phase_duration) {
            state = (state + 1U) % 4U;
            elapsed_seconds = 0;
        }
        setTimer1(1000);
    }

    /* Turn inactive colors off before enabling the next phase. */
    HAL_GPIO_WritePin(GPIOB, all_lights & ~phase_lights[state], GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, phase_lights[state], GPIO_PIN_SET);
    phase_duration = counterLightBuffer[(state & 1U) ? 1 : 2];
    if (state == 0U) {
        first_remaining = counterLightBuffer[0] - elapsed_seconds;
        second_remaining = phase_duration - elapsed_seconds;
    } else if (state == 2U) {
        first_remaining = phase_duration - elapsed_seconds;
        second_remaining = counterLightBuffer[0] - elapsed_seconds;
    } else {
        first_remaining = second_remaining = phase_duration - elapsed_seconds;
    }
    updateDigitBuffer(first_remaining, second_remaining);
}
