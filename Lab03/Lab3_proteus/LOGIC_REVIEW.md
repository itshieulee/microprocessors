# Lab 3 logic review

Source: VXL_VDK_Lab_3_Buttons-Switches.pdf, section 5 (pages 21-24).

## Controls

- Button 1: one mode change per debounced press: 1 -> 2 -> 3 -> 4 -> 1. Holding does not skip modes.
- Modes 2/3/4 edit red/amber/green respectively. The first display pair shows the draft duration; the second shows 02/03/04.
- Button 2: increment once per press, wrapping 99 -> 1. Holding for one second starts repeat every 500 ms.
- Button 3: save the selected draft duration. Changing mode without saving discards that draft.
- In modification modes, both outputs for the selected color blink together at 2 Hz (toggle every 250 ms); other colors are off.
- Normal operation starts with durations red=5, amber=2, green=3 seconds. Each countdown runs to 1, then switches phase immediately, without an extra second at 0.

## Invalid duration combinations

The specification permits each setting in 1-99 but does not define how inconsistent red/amber/green times should be reconciled. For this synchronized two-road implementation, normal operation requires red = amber + green.

Saved values are never silently overwritten. If that equality is false when mode 1 is selected, both roads remain red, both display pairs show 00, and PA1 (Debug) is set high. Press button 1 to return to configuration and correct the values. A valid example is red=6, amber=2, green=4. Once valid, mode 1 restarts the normal cycle.

This validation is an implementation choice for the unspecified case, not an additional requirement stated by the PDF.

## Timing

Timer API durations are milliseconds. TIMER_TICK_MS in Core/Inc/timer.h defaults to 10 ms. main.c derives TIM2 ARR from this constant with the existing 8 MHz HSI and prescaler 7999. If CubeMX regenerates timer initialization, keep its period consistent with TIMER_TICK_MS (default ARR=9).

Timer expiration overshoot is carried into periodic reloads. At 100 ms ticks, a 250 ms half-cycle is quantized to alternating 300/200 ms intervals; the average blink rate remains 2 Hz. Exact 250 ms edges require a tick that divides 250 ms. Button sampling and display scanning are also limited by interrupt resolution.

Display scanning updates segment data while all digits are off, then enables one digit. Digit-enable polarity is unchanged from the supplied implementation (active high).

## Verification

Host-side GPIO tests cover phase countdowns, mode cycling, long presses, debouncing, one-shot save, saved versus unsaved settings, 99-to-1 wrap, invalid configurations, blink frequency, and segment updates while digits are disabled. Timer timing is checked at 1/10/100 ms ticks. The firmware is also compiled and linked with the installed ARM GCC toolchain for STM32F103C6.

Live Proteus simulation has not been verified by these automated tests. The supplied lab3.pdsprj still references the former machine's Workspace_1_7_0 path. Set U1 Program File to the current project's Debug/lab3v2.hex before running the simulation.
