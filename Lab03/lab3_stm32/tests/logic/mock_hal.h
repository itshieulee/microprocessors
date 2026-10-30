#ifndef LAB3_MOCK_HAL_H
#define LAB3_MOCK_HAL_H
#define __MAIN_H
#include <stdint.h>
typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET = 1 } GPIO_PinState;
typedef struct { uint16_t out; } GPIO_TypeDef;
extern GPIO_TypeDef mock_a, mock_b;
#define GPIOA (&mock_a)
#define GPIOB (&mock_b)
#define Debug_GPIO_Port GPIOA
#define button1_GPIO_Port GPIOA
#define button2_GPIO_Port GPIOA
#define button3_GPIO_Port GPIOA
#define Debug_Pin (1U << 1)
#define button1_Pin (1U << 2)
#define button2_Pin (1U << 3)
#define button3_Pin (1U << 4)
#define a_Pin (1U << 0)
#define b_Pin (1U << 1)
#define c_Pin (1U << 2)
#define d_Pin (1U << 3)
#define e_Pin (1U << 4)
#define f_Pin (1U << 5)
#define g_Pin (1U << 6)
#define red1_Pin (1U << 10)
#define red2_Pin (1U << 11)
#define yellow1_Pin (1U << 12)
#define yellow2_Pin (1U << 13)
#define green1_Pin (1U << 14)
#define green2_Pin (1U << 15)
#define dig1_Pin (1U << 12)
#define dig2_Pin (1U << 13)
#define dig3_Pin (1U << 14)
#define dig4_Pin (1U << 15)
static inline uint32_t __get_PRIMASK(void) { return 0; }
static inline void __disable_irq(void) {}
static inline void __set_PRIMASK(uint32_t x) { (void)x; }
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *, uint16_t);
void HAL_GPIO_WritePin(GPIO_TypeDef *, uint16_t, GPIO_PinState);
void HAL_GPIO_TogglePin(GPIO_TypeDef *, uint16_t);
#endif
