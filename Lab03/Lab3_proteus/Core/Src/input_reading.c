#include "input_reading.h"
#include "traffic_light.h"
#include "seven_segment.h"
#include "timer.h"

#define NO_OF_BUTTONS 3U
#define DEBOUNCE_MS 30U
#define LONG_PRESS_MS 1000U
#define REPEAT_MS 500U

static volatile GPIO_PinState buttonBuffer[NO_OF_BUTTONS] = {
    GPIO_PIN_SET, GPIO_PIN_SET, GPIO_PIN_SET
};
static GPIO_PinState raw_previous[NO_OF_BUTTONS] = {
    GPIO_PIN_SET, GPIO_PIN_SET, GPIO_PIN_SET
};
static uint32_t stable_ms[NO_OF_BUTTONS];
static volatile uint32_t held_ms[NO_OF_BUTTONS];
static uint32_t repeat_ms[NO_OF_BUTTONS];
static volatile uint8_t presses[NO_OF_BUTTONS];
static unsigned int mode = 1;
static int draft[3];

static void queue_press(unsigned int i)
{
    if (presses[i] < 255U) ++presses[i];
}

void button_reading(void)
{
    static const uint16_t pins[3] = {button1_Pin, button2_Pin, button3_Pin};
    GPIO_TypeDef *ports[3] = {button1_GPIO_Port, button2_GPIO_Port, button3_GPIO_Port};
    unsigned int i;
    for (i = 0; i < NO_OF_BUTTONS; ++i) {
        GPIO_PinState raw = HAL_GPIO_ReadPin(ports[i], pins[i]);
        if (raw != raw_previous[i]) {
            raw_previous[i] = raw;
            stable_ms[i] = TIMER_TICK_MS;
        } else if (stable_ms[i] < DEBOUNCE_MS) {
            stable_ms[i] += TIMER_TICK_MS;
        }
        if (stable_ms[i] >= DEBOUNCE_MS && raw != buttonBuffer[i]) {
            buttonBuffer[i] = raw;
            held_ms[i] = 0;
            repeat_ms[i] = LONG_PRESS_MS;
            if (raw == GPIO_PIN_RESET) queue_press(i);
        } else if (raw == GPIO_PIN_RESET && buttonBuffer[i] == GPIO_PIN_RESET) {
            if (held_ms[i] < LONG_PRESS_MS) held_ms[i] += TIMER_TICK_MS;
            /* Only the value button auto-repeats; MODE and SET are one-shot. */
            if (i == 1U) {
                if (repeat_ms[i] <= TIMER_TICK_MS) {
                    queue_press(i);
                    repeat_ms[i] = REPEAT_MS;
                } else {
                    repeat_ms[i] -= TIMER_TICK_MS;
                }
            }
        }
    }
}

unsigned char is_button_pressed(uint8_t i)
{
    return i < NO_OF_BUTTONS && buttonBuffer[i] == GPIO_PIN_RESET;
}

unsigned char is_button_pressed_1s(unsigned char i)
{
    return i < NO_OF_BUTTONS && is_button_pressed(i) && held_ms[i] >= LONG_PRESS_MS;
}

static unsigned int take_presses(unsigned int i)
{
    uint32_t interrupt_mask = __get_PRIMASK();
    unsigned int count;
    __disable_irq();
    count = presses[i];
    presses[i] = 0;
    __set_PRIMASK(interrupt_mask);
    return count;
}

static void enter_mode(unsigned int next)
{
    const uint16_t all_lights = red1_Pin | red2_Pin | yellow1_Pin |
                                yellow2_Pin | green1_Pin | green2_Pin;
    mode = next;
    HAL_GPIO_WritePin(GPIOB, all_lights, GPIO_PIN_RESET);
    if (mode == 1U) {
        reset_state();
    } else {
        uint16_t selected = mode == 2U ? (red1_Pin | red2_Pin) :
                            mode == 3U ? (yellow1_Pin | yellow2_Pin) :
                                         (green1_Pin | green2_Pin);
        draft[mode - 2U] = counterLightBuffer[mode - 2U];
        HAL_GPIO_WritePin(GPIOB, selected, GPIO_PIN_SET);
        setTimer_blinkly(250);
    }
}

void input_init(void)
{
    unsigned int i;
    for (i = 0; i < NO_OF_BUTTONS; ++i) {
        buttonBuffer[i] = raw_previous[i] = GPIO_PIN_SET;
        stable_ms[i] = held_ms[i] = 0;
        repeat_ms[i] = LONG_PRESS_MS;
        presses[i] = 0;
        draft[i] = counterLightBuffer[i];
    }
    enter_mode(1);
    setTimer_change_digit(0);
}

void fsm_for_input_processing(void)
{
    unsigned int mode_presses = take_presses(0);
    unsigned int value_presses = take_presses(1);
    unsigned int save_presses = take_presses(2);
    if (mode_presses) {
        enter_mode(((mode - 1U + mode_presses) % 4U) + 1U);
        /* A simultaneous MODE press takes priority over value/save. */
        value_presses = save_presses = 0;
    }
    if (mode == 1U) {
        fsm_traffic_light();
    } else {
        unsigned int color = mode - 2U;
        uint16_t selected = mode == 2U ? (red1_Pin | red2_Pin) :
                            mode == 3U ? (yellow1_Pin | yellow2_Pin) :
                                         (green1_Pin | green2_Pin);
        while (value_presses > 0U) {
            if (draft[color] >= 99) draft[color] = 1;
            else ++draft[color];
            --value_presses;
        }
        if (save_presses) counterLightBuffer[color] = draft[color];
        if (timer_take_flag(1)) {
            HAL_GPIO_TogglePin(GPIOB, selected);
            setTimer_blinkly(250);
        }
        HAL_GPIO_WritePin(Debug_GPIO_Port, Debug_Pin, GPIO_PIN_RESET);
        updateDigitBuffer(draft[color], (int)mode);
    }
    fsm_change_digit();
}
