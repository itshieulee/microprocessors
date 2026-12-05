#ifndef LAB5_CONFIG_H
#define LAB5_CONFIG_H

/* 0: UART echo test; 1: ADC output every 500 ms; 2: final RST/OK protocol. */
#ifndef LAB5_DEMO_MODE
#define LAB5_DEMO_MODE 2
#endif
#if LAB5_DEMO_MODE < 0 || LAB5_DEMO_MODE > 2
#error "LAB5_DEMO_MODE must be 0, 1 or 2"
#endif

/* Proteus build: skip ADC calibration, which fails in this simulation.
 * Set to 1 when building for the physical STM32 board. */
#ifndef LAB5_ADC_CALIBRATION_ENABLED
#define LAB5_ADC_CALIBRATION_ENABLED 0
#endif
#if LAB5_ADC_CALIBRATION_ENABLED != 0 && LAB5_ADC_CALIBRATION_ENABLED != 1
#error "LAB5_ADC_CALIBRATION_ENABLED must be 0 or 1"
#endif

#define LAB5_RX_BUFFER_SIZE 128U
#define LAB5_LED_INTERVAL_MS 500U

#endif
