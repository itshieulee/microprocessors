from pathlib import Path
import subprocess, tempfile

root = Path(__file__).resolve().parents[1]
main = (root / 'Core/Src/main.c').read_text()
block = main.split('/* USER CODE BEGIN 0 */', 1)[1].split('/* USER CODE END 0 */', 1)[0]
prefix = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "sched.c"
#define GPIO_PIN_9 512
#define GPIO_MODE_AF_PP 1
#define GPIO_SPEED_FREQ_HIGH 1
#define GPIOA 0
#define USART_CR1_TE 8
#define USART_CR1_UE 8192
#define USART_SR_TXE 128
#define __HAL_RCC_GPIOA_CLK_ENABLE() ((void)0)
#define __HAL_RCC_USART1_CLK_ENABLE() ((void)0)
typedef struct { unsigned Pin,Mode,Speed; } GPIO_InitTypeDef;
static void HAL_GPIO_Init(int port, GPIO_InitTypeDef *pin) { (void)port; (void)pin; }
static uint32_t HAL_RCC_GetPCLK2Freq(void) { return 8000000; }
static void Error_Handler(void) { abort(); }
static struct { uint32_t CR1, CR2, CR3, BRR, SR, DR; } uart;
#define USART1 (&uart)
'''
suffix = r'''
static char output[100000];
static unsigned length;
static void led1(void) { Demo_Log('1'); }
static void led2(void) { Demo_Log('2'); }
static void led3(void) { Demo_Log('3'); }
static void led4(void) { Demo_Log('4'); }
static void led5(void) { Demo_Log('5'); }
static void drain(unsigned limit) {
    while (demo_read != demo_write && limit-- != 0) {
        assert(length+1 < sizeof(output));
        Demo_Poll(); output[length++] = (char)uart.DR;
    }
    output[length] = 0;
}
static unsigned occurrences(const char *needle) {
    const char *p=output; unsigned n=0;
    while ((p=strstr(p,needle)) != NULL) { ++n; p+=strlen(needle); }
    return n;
}
int main(void) {
    unsigned i;
    SCH_Init(); Demo_Init(); uart.SR = USART_SR_TXE;
    assert(uart.BRR == 69);
    SCH_Add_Task(led1,10*LAB4_TIME_SCALE,50*LAB4_TIME_SCALE); SCH_Add_Task(led2,10*LAB4_TIME_SCALE,100*LAB4_TIME_SCALE);
    SCH_Add_Task(led3,10*LAB4_TIME_SCALE,150*LAB4_TIME_SCALE); SCH_Add_Task(led4,10*LAB4_TIME_SCALE,200*LAB4_TIME_SCALE);
    SCH_Add_Task(led5,10*LAB4_TIME_SCALE,250*LAB4_TIME_SCALE);
    Demo_Register_Tasks();
    /* Limit drain to <= UART capacity: 115 bytes per 10 ms at 115200 8N1. */
    for(i=0;i<520*LAB4_TIME_SCALE;++i) { SCH_Update(); SCH_Dispatch_Tasks(); drain(115); }
    drain(DEMO_TX_SIZE);
    assert(demo_dropped_lines == 0);
#if LAB4_TEST_MODE == 3
    assert(strstr(output,"1000 ms | L1\r\n"));
    assert(strstr(output,"6000 ms | L1\r\n"));
    assert(strstr(output,"51000 ms | L5\r\n"));
    for(i=1000;i<=52000;i+=100) {
        char expected[96]; snprintf(expected,sizeof(expected),
          "%u ms | T\r\n",i);
        assert(strstr(output,expected));
    }
    char *a=strstr(output,"3000 ms | A | oneshot\r\n");
    char *b=strstr(output,"3000 ms | B | oneshot\r\n");
    char *d=strstr(output,"5000 ms | D | oneshot | del X OK\r\n");
    char *c=strstr(output,"7000 ms | C | oneshot\r\n");
    assert(a && b && c && d && a < b && b < d && d < c);
    assert(occurrences(" | A | oneshot") == 1);
    assert(occurrences(" | B | oneshot") == 1);
    assert(occurrences(" | C | oneshot") == 1);
    assert(occurrences(" | D | oneshot") == 1);
    assert(!strstr(output," | X |"));
    ticks=UINT32_MAX;
    Demo_Log('D'); drain(DEMO_TX_SIZE); /* Largest timestamp fits the line buffer. */
    assert(demo_dropped_lines==0);
#else
    assert(strstr(output,"1,100\r\n"));
    assert(strstr(output,"1,600\r\n"));
    assert(strstr(output,"5,5100\r\n"));
    assert(occurrences("1,") != 0);
#if LAB4_TEST_MODE == 1
    for(i=100;i<=5200;i+=10) {
        char expected[24]; sprintf(expected,"T,%u\r\n",i);
        assert(strstr(output,expected));
    }
#else
    char *a=strstr(output,"A,300\r\n"), *b=strstr(output,"B,300\r\n");
    char *d=strstr(output,"D,500\r\n"), *c=strstr(output,"C,700\r\n");
    assert(a && b && c && d && a < b && b < d && d < c);
    assert(occurrences("A,")==1 && occurrences("B,")==1);
    assert(occurrences("C,")==1 && occurrences("D,")==1);
    assert(!strstr(output,"X,"));
#endif
#endif
    /* Full buffer drops whole lines and never writes out of bounds. */
    for(i=0;i<2000;++i) Demo_Log('Z');
    assert(demo_dropped_lines > 0);
    length=0; drain(DEMO_TX_SIZE);
    assert(length > 0 && length < DEMO_TX_SIZE && output[length-1]=='\n');
    printf("PASS demo %d: five LEDs, timestamps, one-shot order/delete, UART capacity and ring wrap\n", LAB4_TEST_MODE);
}
'''
with tempfile.TemporaryDirectory() as temporary:
    p = Path(temporary)
    for mode in [1,2,3]:
        source = p / 'demo_test.c'
        source.write_text(prefix + f'\n#define LAB4_TEST_MODE {mode}\n#define LAB4_TIME_SCALE {10 if mode==3 else 1}U\n' + block + suffix)
        exe = p / 'demo_test.exe'
        subprocess.run(['gcc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-I'+str(root/'Core/Src'), '-I'+str(root/'Core/Inc'), str(source), '-o',str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
