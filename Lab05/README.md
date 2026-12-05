# Lab 05 - UART Communication

Submitted STM32F103C6 firmware and Proteus schematic.

- `lab5/`: STM32CubeIDE project, HAL/CMSIS drivers, FSM documentation and host tests.
- `lab5_schematic/lab5.pdsprj`: Proteus project.
- `lab5/Debug/lab5.hex`: submitted firmware image for simulation.

Import `lab5/` as an existing project in STM32CubeIDE. In Proteus, set
U1's Program File to the HEX above if the saved path does not exist on your
computer, then stop and restart the simulation.

USART2 uses 9600 baud, 8N1: PA2 (TX) connects to terminal RXD and PA3 (RX)
to terminal TXD. PA0 is ADC1 channel 0; PA5 toggles every 500 ms.

Select `LAB5_DEMO_MODE` in `lab5/Core/Inc/lab5_config.h` and rebuild:

| Mode | Demonstration |
|---|---|
| 0 | UART echo |
| 1 | ADC output every 500 ms |
| 2 | Final RST/OK protocol (submitted configuration) |

In mode 2, send the complete `!RST#` command to sample the ADC and receive
`!ADC=value#`. Without `!OK#`, the same cached sample is retransmitted after
each 3-second acknowledgement timeout. Send `!OK#` to end the transaction;
a new `!RST#` takes a fresh sample. The final firmware prints
`LAB5 MODE2 READY` at startup without periodic TRACE logs.

ADC calibration is disabled for Proteus; enable
`LAB5_ADC_CALIBRATION_ENABLED` for a physical STM32 build.

Source files, schematic and HEX are copied unchanged from the submitted
folder. Backups, machine-specific Proteus workspaces and intermediate build
outputs are excluded. The HEX was not rebuilt during upload.
