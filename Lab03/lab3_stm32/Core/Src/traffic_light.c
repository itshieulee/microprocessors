#include "traffic_light.h"
#include "timer.h"
#include "seven_segment.h"

enum TrafficPhase {
    ROAD2_GREEN, ROAD2_YELLOW, ROAD1_GREEN, ROAD1_YELLOW
};

static enum TrafficPhase state;
static int elapsed_seconds;
static int effective_time[3] = {5, 2, 3};
static int timing_adjusted;

static int limit_duration(int duration)
{
    if (duration < 1) return 1;
    if (duration > 99) return 99;
    return duration;
}

int traffic_config_valid(void)
{
    unsigned int i;
    for (i = 0; i < 3U; ++i) {
        if (counterLightBuffer[i] < 1 || counterLightBuffer[i] > 99) return 0;
    }
    return 1;
}

int traffic_effective_duration(unsigned int color)
{
    return color < 3U ? effective_time[color] : -1;
}

static void prepare_timing(void)
{
    unsigned int i;
    int sum;
    for (i = 0; i < 3U; ++i) effective_time[i] = limit_duration(counterLightBuffer[i]);
    sum = effective_time[1] + effective_time[2];
    if (sum > 99) {
        /* Preserve the requested amber/green ratio within the two-digit limit.
         * Round amber up; this loop avoids long multiply/divide instructions. */
        int amber_numerator = effective_time[1] * 99;
        int amber = 0;
        while (amber_numerator > 0) {
            amber_numerator -= sum;
            ++amber;
        }
        if (amber > 98) amber = 98;
        if (amber < 1) amber = 1;
        effective_time[1] = amber;
        effective_time[2] = 99 - amber;
        sum = 99;
    }
    if (effective_time[0] < sum) {
        effective_time[0] = sum;
    } else if (effective_time[0] > sum) {
        /* Use the spare red interval as green for the opposite road. */
        effective_time[2] = effective_time[0] - effective_time[1];
    }
    timing_adjusted = 0;
    for (i = 0; i < 3U; ++i) {
        if (effective_time[i] != counterLightBuffer[i]) timing_adjusted = 1;
    }
}

void reset_state(void)
{
    prepare_timing();
    state = ROAD2_GREEN;
    elapsed_seconds = 0;
    setTimer1(1000);
}

static int phase_duration(void)
{
    switch (state) {
    case ROAD2_GREEN:
    case ROAD1_GREEN:
        return effective_time[2];
    case ROAD2_YELLOW:
    case ROAD1_YELLOW:
        return effective_time[1];
    default:
        return 1;
    }
}

void fsm_traffic_light(void)
{
    static const uint16_t phase_lights[4] = {
        red1_Pin | green2_Pin,
        red1_Pin | yellow2_Pin,
        green1_Pin | red2_Pin,
        yellow1_Pin | red2_Pin
    };
    const uint16_t all_lights = red1_Pin | red2_Pin | yellow1_Pin |
                                yellow2_Pin | green1_Pin | green2_Pin;
    int first_remaining;
    int second_remaining;

    if (timer_take_flag(0)) {
        ++elapsed_seconds;
        if (elapsed_seconds >= phase_duration()) {
            switch (state) {
            case ROAD2_GREEN: state = ROAD2_YELLOW; break;
            case ROAD2_YELLOW: state = ROAD1_GREEN; break;
            case ROAD1_GREEN: state = ROAD1_YELLOW; break;
            default: state = ROAD2_GREEN; break;
            }
            elapsed_seconds = 0;
        }
        setTimer1(1000);
    }

    /* Break before make: remove old colors before enabling the new phase. */
    HAL_GPIO_WritePin(GPIOB, all_lights & ~phase_lights[state], GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, phase_lights[state], GPIO_PIN_SET);
    HAL_GPIO_WritePin(Debug_GPIO_Port, Debug_Pin,
                      timing_adjusted ? GPIO_PIN_SET : GPIO_PIN_RESET);

    switch (state) {
    case ROAD2_GREEN:
        first_remaining = effective_time[0] - elapsed_seconds;
        second_remaining = effective_time[2] - elapsed_seconds;
        break;
    case ROAD2_YELLOW:
        first_remaining = effective_time[1] - elapsed_seconds;
        second_remaining = effective_time[1] - elapsed_seconds;
        break;
    case ROAD1_GREEN:
        first_remaining = effective_time[2] - elapsed_seconds;
        second_remaining = effective_time[1] + effective_time[2] - elapsed_seconds;
        break;
    default:
        first_remaining = effective_time[1] - elapsed_seconds;
        second_remaining = effective_time[1] - elapsed_seconds;
        break;
    }
    updateDigitBuffer(first_remaining, second_remaining);
}
