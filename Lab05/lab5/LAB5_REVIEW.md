# Lab 5 - review and test guide

Project root: `lab5_code/lab5/` (import this inner directory into STM32CubeIDE).
Default mode: `LAB5_DEMO_MODE=2` in `Core/Inc/lab5_config.h`.

## Corrected issues

- Removed the invalid three-argument `strcmp` calls and unsafe unterminated
  string parsing. Commands are recognized only after a complete `! ... #` frame.
- Split the required FSMs into `command_parser.c` and `uart_communication.c`.
- Corrected the response from `!ADC:...#` to `!ADC=...#` (followed by CRLF).
- Replaced a shared overwritten receive buffer/flag with a bounded single-producer,
  single-consumer UART RX queue. Main processes every byte in order. There is no
  periodic clearing of valid input and no blocking UART transmission inside ISR.
- UART overrun/framing errors and failed receive rearming are recovered in main.
  RX overflow discards incomplete parser state so lost fragments cannot form a
  false command. Debug counters expose UART errors and overflow.
- The ADC is calibrated on startup, read with a bounded 5 ms poll timeout, and
  stopped after a single conversion. ADC sample time is 55.5 cycles.
- A request takes one ADC snapshot. Retransmissions reuse exactly the same
  packet even if the potentiometer changes. Timeout starts after TX completion,
  not from an unrelated global 3-second LED timer.
- ACK timeout is 3000 ms. `!OK#` stops retries; a subsequent `!RST#` takes a fresh
  sample. `!OK#` while idle is ignored. Duplicate RST while a transaction is active
  is ignored; finish that transaction with OK before requesting a new sample.
- TX is interrupt-driven. Its packet storage remains valid until completion.
  A 100 ms TX watchdog aborts/retries a stalled transfer without changing ADC.
- PA5 blinks every 500 ms independently of the communication state.
- Kept SWD enabled on PA13/PA14 and synchronized the IOC configuration.
- Fixed the old D-drive linker/debug paths and desktop-x64 IntelliSense settings.
  Original ST/generated copyright/author notices remain unchanged.

## Demo modes

Change `LAB5_DEMO_MODE`, Build, then reload the HEX for that build:

| Mode | Purpose | Expected behavior |
|---|---|---|
| 0 | Section 4 loopback | Each received character is echoed once |
| 1 | Section 5 ADC check | PA0 ADC value is printed every 500 ms |
| 2 | Final protocol | `!RST#` -> `!ADC=1234#`; repeat after 3 s until `!OK#` |

The final protocol intentionally does not echo commands or print `end`, because
those messages are not part of the specified response frame. CR/LF outside a
command are ignored; Enter is not necessary after `#`. Commands are case-sensitive.

## Terminal and pin setup (for your own simulation)

- USART2: PA2/TX -> terminal RXD; terminal TXD -> PA3/RX.
- Terminal: 9600 baud, 8 data bits, no parity, 1 stop bit.
- ADC1_IN0: PA0 from the voltage follower. PA5 is the independent LED output.
- STM32F103 ADC is **12-bit**, range 0..4095. With VDDA/VREF=3.3 V,
  approximately 0 V -> 0, 1.65 V -> 2048, 3.3 V -> 4095.
  The handout's sentence saying "13 bits" and 5 V is inconsistent with this MCU.
  ST datasheet: https://www.st.com/resource/en/datasheet/cd00210843.pdf
- Keep PA0 within 0..VDDA and hidden VDD at 3.3 V, VSS/VSSA at ground.
- New firmware: `Debug/lab5.hex` under this inner project directory.
- At the user's request, the schematic was not changed or live-tested. Its saved
  U1 Program File still points to the old machine path; select the new HEX when
  running your simulation. The saved power-rail script also inherits the default
  VCC/VDD rail; check/configure 3.3 V before interpreting analog readings.
- The old `lab5.pdsprj.HUYTAI102.nguye.workspace` was archived under
  `.codex-backups/schematic-original/`. Binary project timestamps were preserved;
  they are structural metadata, not personal author comments.

## Manual protocol tests

1. Boot mode 2; no ADC packet should appear without a valid request.
2. Set PA0 near 1.65 V; send `!RST#`. Expect approximately `!ADC=2048#`.
3. Do not send OK. The same packet must repeat after the 3-second ACK timeout.
4. Move the potentiometer while waiting: retries must retain the old value.
5. Send `!OK#`. Wait longer than 3 seconds: no more retries.
6. Send `!RST#` again: this transaction must read the new voltage.
7. Send `abc`, `!RS#`, `!RSTX#`, or incomplete `!RST`: no request should start.
8. Send the final `#` after an incomplete `!RST`: one request should start.
9. Send CR/LF after valid commands: no extra requests should occur.
10. While an ADC packet is being sent, a valid OK is remembered; packet memory
    remains intact until TX completion. RST during the active transaction is ignored.

## Verification performed

- `tests/test_protocol.c`: strict parser, split/back-to-back frames, noise,
  exact ACK timeout boundary, cached sample, new session, busy TX, early ACK,
  TX failure/timeout, ADC failure/boundaries and uint32_t timer wrap.
- `tests/verify_io.py`: uses the actual main.c application block with mocked HAL;
  checks modes 0/1/2, byte buffering, overflow resynchronization, real callback
  source, UART recovery, bounded ADC polling and independent LED timing.
- Host tests: PASS. ARM compilation with warnings as errors for all modes: PASS.
- Full ARM build: PASS with no warnings; text=17404, data=120, bss=1944 bytes.
- Host tests do not replace electrical validation or a live Proteus run.

Example host test commands (from project root; gcc and Python must be available):

    gcc -std=c11 -Wall -Wextra -Werror -ICore/Inc tests/test_protocol.c Core/Src/command_parser.c Core/Src/uart_communication.c -o "$env:TEMP\lab5_protocol.exe"
    & "$env:TEMP\lab5_protocol.exe"
    python tests/verify_io.py

Backups are under `.codex-backups/`. No firmware was flashed to a physical board.


## Proteus ADC calibration startup fix

The diagnostic firmware reached UART initialization and ADC initialization,
then reported `BOOT: ADC calibration FAILED`. The original error path stopped
the CPU before the LED polling and UART command processing started.
`LAB5_ADC_CALIBRATION_ENABLED` now defaults to 0 for this Proteus project.
Set it to 1 in `Core/Inc/lab5_config.h` (or a compiler define) for a physical
STM32 board. Calibration failures still stop startup when calibration is enabled;
there is no silent fallback on the hardware configuration. ADC conversion failures
continue to be checked normally. Load the rebuilt `Debug/lab5.hex` after stopping
the simulation; the diagnostic HEX is a separate temporary troubleshooting build.


## Idle sleep to reduce Proteus CPU load

The LED-only busy loop produced an excessive host CPU load warning. The separate
LED-only WFI build ran to 24.6 simulated seconds with the displayed CPU load at
14%, as reported by the user. This supports reducing idle instruction execution;
it does not establish that every earlier CM3_STM32.DLL crash has been resolved.
The main Lab5 loop now calls `__WFI()` after polling the application. SysTick
continues every 1 ms, and UART RX/TX interrupts remain enabled. Thus UART events
can wake the CPU immediately and a pending application event is revisited at the
next tick even if it arrives immediately before sleep. ADC readings remain real,
cached response/retry behavior is unchanged, and calibration remains disabled for
the current Proteus configuration. The complete rebuilt application still needs
a Proteus endurance test with repeated RST/OK transactions and real ADC changes.
