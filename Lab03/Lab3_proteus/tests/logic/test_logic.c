#include "mock_hal.h"
#include "input_reading.h"
#include "traffic_light.h"
#include "seven_segment.h"
#include "timer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

GPIO_TypeDef mock_a, mock_b;
static uint16_t down;
static unsigned int toggles;
static int checking_normal;

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin)
{
    (void)port;
    return (down & pin) ? GPIO_PIN_RESET : GPIO_PIN_SET;
}
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState value)
{
    if (port == GPIOB && (pin & 0x7fU)) assert((mock_a.out & 0xf000U) == 0);
    if (value) port->out |= pin;
    else port->out &= ~pin;
    if (port == GPIOA) {
        unsigned int digits = port->out & 0xf000U;
        assert(!digits || !(digits & (digits - 1U)));
    }
    if (checking_normal)
        assert((mock_b.out & (green1_Pin | green2_Pin)) != (green1_Pin | green2_Pin));
}
void HAL_GPIO_TogglePin(GPIO_TypeDef *port, uint16_t pin)
{
    port->out ^= pin;
    ++toggles;
}
static void advance(unsigned int ms)
{
    assert(ms % TIMER_TICK_MS == 0);
    while (ms) {
        button_reading();
        timerRun();
        fsm_for_input_processing();
        ms -= TIMER_TICK_MS;
    }
}
static void tap(unsigned int i)
{
    static const uint16_t pins[] = {button1_Pin, button2_Pin, button3_Pin};
    down = pins[i]; advance(60); down = 0; advance(60);
}
static int value(void) { return fourDigitBuffer[0] * 10 + fourDigitBuffer[1]; }
static int displayed_mode(void) { return fourDigitBuffer[2] * 10 + fourDigitBuffer[3]; }

int main(int argc, char **argv)
{
    unsigned int i;
    assert(argc == 2);
    input_init();
    fsm_for_input_processing();
    if (!strcmp(argv[1], "phase")) {
        checking_normal = 1;
        assert(value() == 5 && displayed_mode() == 3);
        advance(1000); assert(value() == 4 && displayed_mode() == 2);
        advance(1000); assert(value() == 3 && displayed_mode() == 1);
        advance(1000); assert(value() == 2 && displayed_mode() == 2);
        assert(mock_b.out & yellow2_Pin);
        advance(2000); assert(value() == 3 && displayed_mode() == 5);
        assert(mock_b.out & green1_Pin);
        advance(3000); assert(value() == 2 && displayed_mode() == 2);
        advance(2000); assert(value() == 5 && displayed_mode() == 3);
    } else if (!strcmp(argv[1], "buttons")) {
        down = button1_Pin; advance(2000); down = 0; advance(60);
        assert(displayed_mode() == 2 && value() == 5);
        down = button2_Pin; advance(200); down = 0; advance(60);
        assert(value() == 6 && counterLightBuffer[0] == 5);
        tap(2); assert(counterLightBuffer[0] == 6);
        tap(0); assert(displayed_mode() == 3);
        tap(0); assert(displayed_mode() == 4);
        tap(0);
        assert(counterLightBuffer[0] == 6 && !traffic_config_valid());
        assert((mock_b.out & (red1_Pin | red2_Pin)) == (red1_Pin | red2_Pin));
        assert(mock_a.out & Debug_Pin);
        tap(0); tap(0); tap(0);
        tap(1); tap(2);
        assert(counterLightBuffer[2] == 4 && traffic_config_valid());
        tap(0); assert(!(mock_a.out & Debug_Pin));
        assert(value() == 6 && displayed_mode() == 4);
    } else if (!strcmp(argv[1], "hold")) {
        tap(0);
        down = button2_Pin; advance(1100);
        assert(value() == 7);
        advance(500); assert(value() == 8);
        down = 0; advance(60);
        advance(1500); assert(value() == 8);
        assert(counterLightBuffer[0] == 5);
    } else if (!strcmp(argv[1], "range")) {
        tap(0);
        for (i = 0; i < 94; ++i) {
            tap(1);
            assert(value() == (int)i + 6);
            assert(displayed_mode() == 2);
        }
        assert(value() == 99);
        tap(1); assert(value() == 1);
        tap(0); tap(0); tap(0); tap(0);
        assert(value() == 5); /* An unsaved edit is discarded. */
    } else if (!strcmp(argv[1], "bounce")) {
        for (i = 0; i < 10; ++i) {
            down = button1_Pin; advance(10); down = 0; advance(10);
        }
        assert(is_button_pressed(0) == 0);
        assert(is_button_pressed(255) == 0 && is_button_pressed_1s(255) == 0);
        tap(0); assert(displayed_mode() == 2);
    } else if (!strcmp(argv[1], "blink")) {
        down = button1_Pin; advance(30); down = 0;
        assert(displayed_mode() == 2);
        toggles = 0;
        advance(1000); assert(toggles == 4);
        assert(counterTime[1] >= 0);
    } else if (!strcmp(argv[1], "display")) {
        for (i = 0; i <= 99; ++i) {
            updateDigitBuffer((int)i, 99 - (int)i);
            assert(fourDigitBuffer[0] == (int)i / 10);
            assert(fourDigitBuffer[1] == (int)i % 10);
            assert(fourDigitBuffer[2] == (99 - (int)i) / 10);
            assert(fourDigitBuffer[3] == (99 - (int)i) % 10);
        }
    } else if (!strcmp(argv[1], "timer")) {
        setTimer_blinkly(250);
        toggles = 0;
        for (i = 0; i < 2000U / TIMER_TICK_MS; ++i) {
            timerRun();
            if (timer_take_flag(1)) { ++toggles; setTimer_blinkly(250); }
        }
        assert(toggles == 8);
        setTimer1(1000);
        for (i = 0; i < 1000U / TIMER_TICK_MS; ++i) timerRun();
        assert(timer_take_flag(0) && counterTime[0] == 0);
        for (i = 0; i < 100; ++i) timerRun();
        assert(!timer_take_flag(0) && counterTime[0] == 0);
    } else assert(0);
    puts("PASS");
    return 0;
}
