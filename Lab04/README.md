# Lab 04 - Cooperative Scheduler

Submitted STM32F103C6 firmware and Proteus schematic.

- `lab4-code/`: STM32CubeIDE project, HAL/CMSIS drivers and host tests.
- `lab4/`: Proteus schematic.
- `lab4-code/Debug/lab4.hex`: submitted firmware image for simulation.

Import `lab4-code/` as an existing project in STM32CubeIDE. In Proteus, set
U1's Program File to the HEX above if the saved path does not exist on your
computer. Stop and restart simulation after changing the firmware.

Select `LAB4_TEST_MODE` in `lab4-code/Core/Inc/lab4_demo.h` and rebuild:

| Mode | Demonstration |
|---|---|
| 0 | Five LED tasks only |
| 1 | Original LED periods 0.5/1/1.5/2/2.5 s and 10 ms timestamps |
| 2 | Original LED periods plus one-shot ordering and task cancellation |
| 3 | Compact logs; delays and periods multiplied by 10 for easier reading |

The hardware timer tick remains 10 ms in every mode. Use modes 1/2 for the
original lab timing requirements. USART1 TX uses PA9 at 115200 baud, 8N1;
connect PA9 to the Virtual Terminal RXD. LEDs on PA1..PA5 are active-low.

Backups, machine-specific Proteus workspace files and generated build objects
are excluded. The source and submitted HEX are preserved without rebuilding.
