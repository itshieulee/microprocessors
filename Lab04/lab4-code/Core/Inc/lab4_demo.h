#ifndef LAB4_DEMO_H
#define LAB4_DEMO_H
/* 0: five LEDs only; 1: LEDs + 10 ms timestamps;
 * 2: LEDs + one-shot/order/delete; 3: short logs, all demonstrations at 10x slower timing.
 * Rebuild after changing.
 */
#ifndef LAB4_TEST_MODE
#define LAB4_TEST_MODE 3
#endif
#if LAB4_TEST_MODE < 0 || LAB4_TEST_MODE > 3
#error "LAB4_TEST_MODE must be 0, 1, 2 or 3"
#endif

/* Mode 3 is for reading. Use modes 1/2 for the brief's original timings. */
#if LAB4_TEST_MODE == 3
#define LAB4_TIME_SCALE 10U
#else
#define LAB4_TIME_SCALE 1U
#endif

void Demo_Log(char event);
void Demo_Init(void);
void Demo_Poll(void);
void Demo_Register_Tasks(void);

#endif
