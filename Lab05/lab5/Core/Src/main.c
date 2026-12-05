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
#include "lab5_config.h"
#include "command_parser.h"
#include "uart_communication.h"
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
ADC_HandleTypeDef hadc1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* The UART ISR only queues bytes/rearms RX. Both FSMs run in main context. */
static uint8_t rx_byte;
static uint8_t rx_buffer[LAB5_RX_BUFFER_SIZE];
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;
static volatile uint8_t rx_desynchronized;
static volatile uint8_t rx_recovery_required;
static volatile uint8_t tx_complete;
volatile uint32_t uart_rx_overflows;
volatile uint32_t uart_rx_errors;
volatile uint32_t adc_read_errors;
static uint32_t last_led_ms;

#if LAB5_DEMO_MODE == 0
static uint8_t echo_byte;
#elif LAB5_DEMO_MODE == 1
static uint8_t sensor_packet[16];
static uint32_t last_sensor_ms;
#endif

static uint8_t rx_pop(uint8_t *byte)
{
    uint8_t tail = rx_tail;
    if (tail == rx_head) {
        return 0;
    }
    *byte = rx_buffer[tail];
    __DMB();
    rx_tail = (tail + 1U) & (LAB5_RX_BUFFER_SIZE - 1U);
    return 1;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        uint8_t next = (rx_head + 1U) & (LAB5_RX_BUFFER_SIZE - 1U);
        if (next == rx_tail) {
            ++uart_rx_overflows;
            rx_desynchronized = 1;
        } else {
            rx_buffer[rx_head] = rx_byte;
            __DMB();
            rx_head = next;
        }
        if (HAL_UART_Receive_IT(&huart2, &rx_byte, 1) != HAL_OK) {
            rx_recovery_required = 1;
        }
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        tx_complete = 1;
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        ++uart_rx_errors;
        rx_desynchronized = 1;
        rx_recovery_required = 1;
    }
}

#if LAB5_DEMO_MODE != 0
static uint8_t read_adc(uint16_t *value)
{
    HAL_StatusTypeDef result;
    if (HAL_ADC_Start(&hadc1) != HAL_OK) {
        ++adc_read_errors;
        return 0;
    }
    result = HAL_ADC_PollForConversion(&hadc1, 5U);
    if (result == HAL_OK) {
        *value = (uint16_t)HAL_ADC_GetValue(&hadc1);
    }
    if (HAL_ADC_Stop(&hadc1) != HAL_OK || result != HAL_OK) {
        ++adc_read_errors;
        return 0;
    }
    return 1;
}
#endif

static uint8_t start_tx(const uint8_t *data, uint16_t length)
{
    if (huart2.gState != HAL_UART_STATE_READY) {
        return 0;
    }
    tx_complete = 0;
    return HAL_UART_Transmit_IT(&huart2, (uint8_t *)data, length) == HAL_OK;
}

#if LAB5_DEMO_MODE == 2
static void abort_tx(void)
{
    (void)HAL_UART_AbortTransmit(&huart2);
    tx_complete = 0;
}

static uart_tx_event_t take_tx_event(void)
{
    uint32_t mask = __get_PRIMASK();
    uint8_t complete;
    __disable_irq();
    complete = tx_complete;
    tx_complete = 0;
    __set_PRIMASK(mask);
    return complete ? UART_TX_COMPLETE : UART_TX_NO_EVENT;
}
#endif

static void recover_rx(void)
{
    uint32_t mask = __get_PRIMASK();
    uint8_t recover;
    uint8_t reset;
    __disable_irq();
    recover = rx_recovery_required;
    reset = rx_desynchronized;
    rx_recovery_required = 0;
    rx_desynchronized = 0;
    if (reset) {
        /* A dropped byte must never join two fragments into a false command. */
        rx_tail = rx_head;
    }
    __set_PRIMASK(mask);
    if (reset) {
        command_parser_init();
    }
    if (recover) {
        (void)HAL_UART_AbortReceive(&huart2);
        __HAL_UART_CLEAR_OREFLAG(&huart2);
        if (HAL_UART_Receive_IT(&huart2, &rx_byte, 1) != HAL_OK) {
            rx_recovery_required = 1;
        }
    }
}

static void lab5_app_init(void)
{
    command_parser_init();
    rx_head = rx_tail = 0;
    rx_desynchronized = rx_recovery_required = tx_complete = 0;
    uart_rx_overflows = uart_rx_errors = adc_read_errors = 0;
    last_led_ms = HAL_GetTick();
#if LAB5_DEMO_MODE != 0
    if (LAB5_ADC_CALIBRATION_ENABLED &&
        HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) {
        Error_Handler();
    }
#endif
#if LAB5_DEMO_MODE == 1
    last_sensor_ms = HAL_GetTick();
#elif LAB5_DEMO_MODE == 2
    const uart_comm_port_t port = { read_adc, start_tx, abort_tx };
    uart_communication_init(&port);
#endif
    if (HAL_UART_Receive_IT(&huart2, &rx_byte, 1) != HAL_OK) {
        Error_Handler();
    }
}

static void lab5_app_poll(void)
{
    uint32_t now;
    recover_rx();
    now = HAL_GetTick();
    if ((uint32_t)(now - last_led_ms) >= LAB5_LED_INTERVAL_MS) {
        last_led_ms = now;
        HAL_GPIO_TogglePin(LED_RED_GPIO_Port, LED_RED_Pin);
    }
#if LAB5_DEMO_MODE == 0
    if (huart2.gState == HAL_UART_STATE_READY && rx_pop(&echo_byte)) {
        (void)start_tx(&echo_byte, 1);
    }
#elif LAB5_DEMO_MODE == 1
    uint8_t ignored;
    uint16_t value;
    while (rx_pop(&ignored)) { /* No command protocol in ADC-only demo. */ }
    if ((uint32_t)(now - last_sensor_ms) >= 500U &&
        huart2.gState == HAL_UART_STATE_READY) {
        last_sensor_ms = now;
        if (read_adc(&value)) {
            int size = snprintf((char *)sensor_packet, sizeof(sensor_packet),
                                "%u\r\n", (unsigned)value);
            if (size > 0 && (unsigned)size < sizeof(sensor_packet)) {
                (void)start_tx(sensor_packet, (uint16_t)size);
            }
        }
    }
#else
    uint8_t byte;
    unsigned budget = LAB5_RX_BUFFER_SIZE;
    while (budget-- != 0 && !rx_desynchronized && rx_pop(&byte)) {
        command_parser_fsm(byte);
        uart_communication_fsm(command_parser_take_command(), HAL_GetTick(),
                               take_tx_event());
    }
    uart_communication_fsm(COMMAND_NONE, HAL_GetTick(), take_tx_event());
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
  MX_ADC1_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  lab5_app_init();
#if LAB5_DEMO_MODE == 2
  /* Identify the final firmware before accepting protocol commands. */
  static const uint8_t ready[] = "LAB5 MODE2 READY\r\n";
  (void)HAL_UART_Transmit(&huart2, (uint8_t *)ready,
                          (uint16_t)(sizeof(ready) - 1U), 100U);
#endif
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    lab5_app_poll();
    /* UART IRQ or the 1 ms SysTick wakes the core for the next poll.
     * A tick bounds the wait even if an IRQ arrives just before WFI. */
    __WFI();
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV2;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */
  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }
  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 9600;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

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
  HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : LED_RED_Pin */
  GPIO_InitStruct.Pin = LED_RED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_RED_GPIO_Port, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */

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
