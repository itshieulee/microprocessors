# Lab 3 logic review

Source: VXL_VDK_Lab_3_Buttons-Switches.pdf, section 5 (pages 21-24).

## Controls

- Button 1: one mode change per debounced press: 1 -> 2 -> 3 -> 4 -> 1. Holding does not skip modes.
- Modes 2/3/4 edit red/amber/green respectively. The first display pair shows the draft duration; the second shows 02/03/04.
- Button 2: increment once per press, wrapping 99 -> 1. Holding for one second starts repeat every 500 ms.
- Button 3: save the selected draft duration. Changing mode without saving discards that draft.
- In modification modes, both outputs for the selected color blink together at 2 Hz (toggle every 250 ms); other colors are off.
- Normal operation starts with durations red=5, amber=2, green=3 seconds. Each countdown runs to 1, then switches phase immediately, without an extra second at 0.

## Adaptive timing and conflicting settings

Requested values remain stored in counterLightBuffer and continue to be shown in modification modes. Normal mode takes a snapshot on entry and derives effective times, so configuration edits cannot truncate an active traffic phase.

- R = Y + G: keep the four original phases unchanged.
- R > Y + G: extend effective green to R - Y. This gives the opposite road useful green time throughout the long red interval instead of leaving both roads stopped. For example 60/2/3 runs as 60/2/58.
- R < Y + G: extend effective red to Y + G. A shorter requested red is never allowed to enable a conflicting green while the other road remains green or amber.
- If Y + G > 99, proportionally fit Y and G to a total of 99 seconds, rounding amber up and keeping both in 1-98. For example, requested Y=99/G=99 becomes effective Y=50/G=49. This is necessary to keep the normal red countdown representable on two digits. Then apply the red/green reconciliation above. Every effective duration remains in 1-99, with effective R = effective Y + effective G.
- PA1 (Debug) is high when any effective duration differs from its requested setting. It is an adjustment indication, not a frozen error state. Modification modes clear this indication while displaying the selected setting.

The normal sequence is road 2 green -> road 2 amber -> road 1 green -> road 1 amber -> repeat. There is no timed all-red holding phase. Old colors are removed before new colors are enabled. During normal operation, a road may be green or amber only while the other road is red. Both-green blinking in modification mode 4 is still the behavior required by the lab specification, and is separate from normal operation.

Examples (requested R/Y/G -> effective R/Y/G): 60/2/3 -> 60/2/58; 9/2/3 -> 9/2/7; 1/2/3 -> 5/2/3; 1/99/99 -> 99/50/49. Requested settings remain visible in modification modes; mode 1 shows the actual effective countdowns. PA1 indicates any difference.

## Timing

Timer API durations are milliseconds. TIMER_TICK_MS in Core/Inc/timer.h defaults to 10 ms. main.c derives TIM2 ARR from this constant with the existing 8 MHz HSI and prescaler 7999. If CubeMX regenerates timer initialization, keep its period consistent with TIMER_TICK_MS (default ARR=9).

Timer expiration overshoot is carried into periodic reloads. At 100 ms ticks, a 250 ms half-cycle is quantized to alternating 300/200 ms intervals; the average blink rate remains 2 Hz. Exact 250 ms edges require a tick that divides 250 ms. Button sampling and display scanning are also limited by interrupt resolution.

Display scanning updates segment data while all digits are off, then enables one digit. Digit-enable polarity is unchanged from the supplied implementation (active high).

## Verification

Host-side GPIO tests cover phase countdowns, mode cycling, long presses, debouncing, one-shot save, saved versus unsaved settings, 99-to-1 wrap, adaptive timing, full-cycle color durations, blink frequency, and segment updates while digits are disabled. Timer timing is checked at 1/10/100 ms ticks. The firmware is also compiled and linked with the installed ARM GCC toolchain for STM32F103C6.

Live Proteus simulation has not been verified by these automated tests. Set U1 Program File to the current project's Debug/lab3v2.hex and Stop/Run after rebuilding to load the current firmware.
