/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "sched.h"
#include "func.h"
#include "lab4_demo.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* UART1 TX-only demonstration on PA9, 115200 baud, 8N1.
 * Configured here in USER CODE, without requiring extra HAL UART sources.
 * PA9 is reserved for TX; do not assign it to another function in CubeMX.
 * The main loop drains the buffer; callbacks and the ISR never wait for UART.
 */
#if LAB4_TEST_MODE == 3
#define DEMO_TX_SIZE 1024U
#else
#define DEMO_TX_SIZE 256U
#endif
#if LAB4_TEST_MODE != 0
static char demo_tx[DEMO_TX_SIZE];
#endif
static uint16_t demo_write;
static uint16_t demo_read;
volatile uint32_t demo_dropped_lines;

void Demo_Init(void)
{
#if LAB4_TEST_MODE != 0
  GPIO_InitTypeDef pin = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART1_CLK_ENABLE();
  pin.Pin = GPIO_PIN_9;
  pin.Mode = GPIO_MODE_AF_PP;
  pin.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &pin);
  USART1->CR1 = 0;
  USART1->CR2 = 0;
  USART1->CR3 = 0;
  USART1->BRR = (HAL_RCC_GetPCLK2Freq() + 57600U) / 115200U;
  USART1->CR1 = USART_CR1_TE | USART_CR1_UE;
#endif
  demo_read = 0;
  demo_write = 0;
  demo_dropped_lines = 0;
}

void Demo_Log(char event)
{
#if LAB4_TEST_MODE != 0
  char line[96];
  uint32_t time = get_time();
  uint16_t length;
  uint16_t i;
#if LAB4_TEST_MODE == 3
  int written;
  if (event >= '1' && event <= '5') {
    written = snprintf(line, sizeof(line), "%lu ms | L%c\r\n",
        (unsigned long)time, event);
  } else if (event == 'D') {
    written = snprintf(line, sizeof(line), "%lu ms | D | oneshot | del X OK\r\n",
        (unsigned long)time);
  } else if (event == 'A' || event == 'B' || event == 'C') {
    written = snprintf(line, sizeof(line), "%lu ms | %c | oneshot\r\n",
        (unsigned long)time, event);
  } else if (event == 'X') {
    written = snprintf(line, sizeof(line), "%lu ms | X | oneshot | ERROR\r\n",
        (unsigned long)time);
  } else {
    written = snprintf(line, sizeof(line), "%lu ms | %c\r\n",
        (unsigned long)time, event);
  }
  if (written < 0 || (unsigned)written >= sizeof(line)) {
    ++demo_dropped_lines;
    return;
  }
  length = (uint16_t)written;
#else
  char reverse[10];
  uint8_t n = 0;
  length = 0;
  line[length++] = event;
  line[length++] = ',';
  do {
    reverse[n++] = (char)('0' + time % 10U);
    time /= 10U;
  } while (time != 0);
  while (n != 0) {
    line[length++] = reverse[--n];
  }
  line[length++] = '\r';
  line[length++] = '\n';
#endif
  if (((demo_read - demo_write - 1U) & (DEMO_TX_SIZE - 1U)) < length) {
    ++demo_dropped_lines;
    return;
  }
  for (i = 0; i < length; ++i) {
    demo_tx[demo_write] = line[i];
    demo_write = (demo_write + 1U) & (DEMO_TX_SIZE - 1U);
  }
#else
  (void)event;
#endif
}

void Demo_Poll(void)
{
#if LAB4_TEST_MODE != 0
  if (demo_read != demo_write && (USART1->SR & USART_SR_TXE) != 0) {
    USART1->DR = (uint8_t)demo_tx[demo_read];
    demo_read = (demo_read + 1U) & (DEMO_TX_SIZE - 1U);
  }
#endif
}

#if LAB4_TEST_MODE == 1 || LAB4_TEST_MODE == 3
static void demo_tick(void) { Demo_Log('T'); }
#endif
#if LAB4_TEST_MODE == 2 || LAB4_TEST_MODE == 3
static uint32_t demo_cancel_id;
static void demo_a(void) { Demo_Log('A'); }
static void demo_b(void) { Demo_Log('B'); }
static void demo_c(void) { Demo_Log('C'); }
static void demo_should_not_run(void) { Demo_Log('X'); }
static void demo_cancel(void)
{
  if (SCH_Delete_Task(demo_cancel_id) != RETURN_NORMAL) {
    Error_Handler();
  }
  Demo_Log('D');
}
#endif

void Demo_Register_Tasks(void)
{
#if LAB4_TEST_MODE == 1 || LAB4_TEST_MODE == 3
  if (SCH_Add_Task(demo_tick, 10U * LAB4_TIME_SCALE, 1U * LAB4_TIME_SCALE) == NO_TASK_ID) {
    Error_Handler();
  }
#endif
#if LAB4_TEST_MODE == 2 || LAB4_TEST_MODE == 3
  /* Register C before A to verify deadline order, not registration order. */
  if (SCH_Add_Task(demo_c, 70U * LAB4_TIME_SCALE, 0U * LAB4_TIME_SCALE) == NO_TASK_ID ||
      SCH_Add_Task(demo_a, 30U * LAB4_TIME_SCALE, 0U * LAB4_TIME_SCALE) == NO_TASK_ID ||
      SCH_Add_Task(demo_b, 30U * LAB4_TIME_SCALE, 0U * LAB4_TIME_SCALE) == NO_TASK_ID) {
    Error_Handler();
  }
  demo_cancel_id = SCH_Add_Task(demo_should_not_run, 90U * LAB4_TIME_SCALE, 0U * LAB4_TIME_SCALE);
  if (demo_cancel_id == NO_TASK_ID ||
      SCH_Add_Task(demo_cancel, 50U * LAB4_TIME_SCALE, 0U * LAB4_TIME_SCALE) == NO_TASK_ID) {
    Error_Handler();
  }
#endif
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  SCH_Init();
  Demo_Init();
  /* DELAY and PERIOD are ticks: one TIM2 tick is 10 ms.
   * Mode 3 scales delays and periods by 10 for readable observation.
   * Each callback toggles its LED, so its full on/off cycle is twice PERIOD.
   */
  if (SCH_Add_Task(turnREDLED, 10U * LAB4_TIME_SCALE, 50U * LAB4_TIME_SCALE) == NO_TASK_ID ||
      SCH_Add_Task(turnYELLOWLED, 10U * LAB4_TIME_SCALE, 100U * LAB4_TIME_SCALE) == NO_TASK_ID ||
      SCH_Add_Task(turnGREENLED, 10U * LAB4_TIME_SCALE, 150U * LAB4_TIME_SCALE) == NO_TASK_ID ||
      SCH_Add_Task(turnRED, 10U * LAB4_TIME_SCALE, 200U * LAB4_TIME_SCALE) == NO_TASK_ID ||
      SCH_Add_Task(turnGreen, 10U * LAB4_TIME_SCALE, 250U * LAB4_TIME_SCALE) == NO_TASK_ID)
  {
    Error_Handler();
  }
  Demo_Register_Tasks();
  if (HAL_TIM_Base_Start_IT(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  SCH_Dispatch_Tasks();
      Demo_Poll();
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 7999;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 9;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, red_led_Pin|yellow_led_Pin|green_led_Pin|red2_led_Pin
                          |green2_led_Pin, GPIO_PIN_SET);

  /*Configure GPIO pins : red_led_Pin yellow_led_Pin green_led_Pin red2_led_Pin
                           green2_led_Pin */
  GPIO_InitStruct.Pin = red_led_Pin|yellow_led_Pin|green_led_Pin|red2_led_Pin
                          |green2_led_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM2)
  {
    SCH_Update();
  }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
