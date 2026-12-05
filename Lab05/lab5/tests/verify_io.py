from pathlib import Path
import subprocess, tempfile

root = Path(__file__).resolve().parents[1]
main = (root/'Core/Src/main.c').read_text()
block = main.split('/* USER CODE BEGIN 0 */',1)[1].split('/* USER CODE END 0 */',1)[0]
prefix = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lab5_config.h"
#include "command_parser.h"
#include "uart_communication.h"
typedef enum { HAL_OK, HAL_ERROR, HAL_BUSY, HAL_TIMEOUT } HAL_StatusTypeDef;
#define USART2 ((void *)2)
#define HAL_UART_STATE_READY 1U
#define HAL_UART_STATE_BUSY_TX 2U
#define LED_RED_GPIO_Port 0
#define LED_RED_Pin 32
typedef struct { void *Instance; unsigned gState; } UART_HandleTypeDef;
static UART_HandleTypeDef huart2 = {USART2,HAL_UART_STATE_READY};
static uint32_t clock_ms, primask;
static unsigned rx_arms, rx_aborts, led_toggles;
static uint8_t arm_fail;
static unsigned tx_count;
static char tx_log[64][32];
static uint8_t *rx_target;
static uint32_t HAL_GetTick(void) { return clock_ms; }
static uint32_t __get_PRIMASK(void) { return primask; }
static void __disable_irq(void) { primask=1; }
static void __set_PRIMASK(uint32_t value) { primask=value; }
#define __DMB() ((void)0)
static void Error_Handler(void) { abort(); }
static void HAL_GPIO_TogglePin(int port,int pin) { (void)port;(void)pin;++led_toggles; }
static HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *u,uint8_t *p,unsigned n)
{ (void)u; assert(n==1); ++rx_arms; rx_target=p; return arm_fail?HAL_ERROR:HAL_OK; }
static HAL_StatusTypeDef HAL_UART_AbortReceive(UART_HandleTypeDef *u)
{ (void)u; ++rx_aborts; return HAL_OK; }
#define __HAL_UART_CLEAR_OREFLAG(u) ((void)(u))
static HAL_StatusTypeDef HAL_UART_Transmit_IT(UART_HandleTypeDef *u,uint8_t *p,uint16_t n)
{
    assert(u->gState==HAL_UART_STATE_READY && tx_count<64 && n<32);
    memcpy(tx_log[tx_count],p,n);tx_log[tx_count++][n]=0;
    u->gState=HAL_UART_STATE_BUSY_TX;return HAL_OK;
}
#if LAB5_DEMO_MODE != 0
typedef struct { unsigned dummy; } ADC_HandleTypeDef;
static ADC_HandleTypeDef hadc1;
static uint16_t mock_adc=1234;
static unsigned adc_reads, adc_stops, calibration_calls;
static uint8_t adc_timeout;
static HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef *a) { (void)a;return HAL_OK; }
static HAL_StatusTypeDef HAL_ADC_PollForConversion(ADC_HandleTypeDef *a,uint32_t timeout)
{ (void)a; assert(timeout==5);return adc_timeout?HAL_TIMEOUT:HAL_OK; }
static uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *a) { (void)a;++adc_reads;return mock_adc; }
static HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef *a) { (void)a;++adc_stops;return HAL_OK; }
static HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(ADC_HandleTypeDef *a) { (void)a;++calibration_calls;return LAB5_ADC_CALIBRATION_ENABLED?HAL_OK:HAL_ERROR; }
#endif
#if LAB5_DEMO_MODE == 2
static HAL_StatusTypeDef HAL_UART_AbortTransmit(UART_HandleTypeDef *u)
{ u->gState=HAL_UART_STATE_READY;return HAL_OK; }
#endif
'''
suffix = r'''
static void receive(uint8_t byte)
{
    assert(rx_target);*rx_target=byte;HAL_UART_RxCpltCallback(&huart2);
}
static void finish_tx(void)
{
    huart2.gState=HAL_UART_STATE_READY;HAL_UART_TxCpltCallback(&huart2);
}
#if LAB5_DEMO_MODE == 2
static void type_command(const char *s)
{ while(*s){ receive((uint8_t)*s++);lab5_app_poll(); } }
#endif
int main(void)
{
    unsigned i;
    lab5_app_init();
#if LAB5_DEMO_MODE != 0
    assert(calibration_calls == LAB5_ADC_CALIBRATION_ENABLED);
#endif
    assert(rx_arms==1);
    UART_HandleTypeDef other={ (void*)3,HAL_UART_STATE_READY };
    HAL_UART_RxCpltCallback(&other);assert(rx_arms==1);
#if LAB5_DEMO_MODE == 0
    receive('A');lab5_app_poll();receive('B');lab5_app_poll();receive('C');lab5_app_poll();
    assert(tx_count==1 && !strcmp(tx_log[0],"A"));
    finish_tx();lab5_app_poll();assert(tx_count==2 && !strcmp(tx_log[1],"B"));
    finish_tx();lab5_app_poll();assert(tx_count==3 && !strcmp(tx_log[2],"C"));
    finish_tx();
#elif LAB5_DEMO_MODE == 1
    clock_ms=499;lab5_app_poll();assert(tx_count==0);
    clock_ms=500;lab5_app_poll();assert(tx_count==1 && !strcmp(tx_log[0],"1234\r\n"));
    finish_tx();mock_adc=4095;clock_ms=1000;lab5_app_poll();
    assert(tx_count==2 && !strcmp(tx_log[1],"4095\r\n"));finish_tx();
#else
    type_command("noise!RST#\r\n");
    assert(tx_count==1 && adc_reads==1 && !strcmp(tx_log[0],"!ADC=1234#\r\n"));
    clock_ms=20;finish_tx();lab5_app_poll();
    mock_adc=2345;clock_ms=3019;lab5_app_poll();assert(tx_count==1);
    clock_ms=3020;lab5_app_poll();assert(tx_count==2 && adc_reads==1);
    assert(!strcmp(tx_log[0],tx_log[1]));
    type_command("!OK#");clock_ms=3033;finish_tx();lab5_app_poll();
    assert(uart_communication_get_state()==UART_COMM_IDLE);
    receive('!');receive('R');receive('S');lab5_app_poll();
    /* Force an RX overflow between two potential command fragments. */
#endif
    for(i=0;i<LAB5_RX_BUFFER_SIZE+20;++i)receive('q');
    assert(uart_rx_overflows>0);lab5_app_poll();
#if LAB5_DEMO_MODE == 2
    type_command("T#");assert(tx_count==2);
    type_command("!RST#");assert(tx_count==3 && adc_reads==2);
    assert(!strcmp(tx_log[2],"!ADC=2345#\r\n"));
#endif
    unsigned arms_before=rx_arms;
    HAL_UART_ErrorCallback(&huart2);lab5_app_poll();
    assert(uart_rx_errors==1 && rx_aborts>=1 && rx_arms>arms_before);
    arm_fail=1;receive('q');lab5_app_poll();assert(rx_recovery_required);
    arm_fail=0;lab5_app_poll();assert(!rx_recovery_required);
    primask=1;lab5_app_poll();assert(primask==1);primask=0;
    clock_ms+=500;lab5_app_poll();assert(led_toggles>0);
#if LAB5_DEMO_MODE != 0
    uint16_t value=0;adc_timeout=1;
    unsigned stopped_before=adc_stops;
    assert(!read_adc(&value) && adc_read_errors>0 && adc_stops>stopped_before);
#endif
    printf("PASS IO mode %d: real RX/TX callbacks, buffering, overflow resync, UART recovery, ADC timeout, LED\n",LAB5_DEMO_MODE);
}
'''
with tempfile.TemporaryDirectory() as temporary:
    p=Path(temporary)
    for mode, calibration in [(m,c) for m in [0,1,2] for c in [0,1]]:
        source=p/'test_io.c'; exe=p/'test_io.exe'
        source.write_text(f'#define LAB5_DEMO_MODE {mode}\n#define LAB5_ADC_CALIBRATION_ENABLED {calibration}\n'+prefix+block+suffix)
        subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror',
                        '-I'+str(root/'Core/Inc'),str(source),
                        str(root/'Core/Src/command_parser.c'),
                        str(root/'Core/Src/uart_communication.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
