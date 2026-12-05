#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "command_parser.h"
#include "uart_communication.h"

static uint16_t adc;
static unsigned samples, sends, aborts;
static uint8_t adc_ok, tx_ok;
static char last_packet[32];
static uint8_t sample_adc(uint16_t *value)
{
    ++samples;
    *value = adc;
    return adc_ok;
}
static uint8_t send_packet(const uint8_t *data, uint16_t length)
{
    if (!tx_ok) return 0;
    assert(length < sizeof(last_packet));
    memcpy(last_packet, data, length); last_packet[length] = 0;
    ++sends;
    return 1;
}
static void abort_packet(void) { ++aborts; }
static void reset(void)
{
    const uart_comm_port_t port = {sample_adc,send_packet,abort_packet};
    adc = 1234; adc_ok = tx_ok = 1;
    samples = sends = aborts = 0;
    memset(last_packet,0,sizeof(last_packet));
    command_parser_init();
    uart_communication_init(&port);
}
static unsigned parse(const char *text, command_t *out)
{
    unsigned count = 0;
    while (*text) {
        command_parser_fsm((uint8_t)*text++);
        command_t command = command_parser_take_command();
        if (command != COMMAND_NONE) out[count++] = command;
    }
    return count;
}

int main(void)
{
    command_t commands[16];
    unsigned i;
    reset();
    assert(parse("junk\r\nRST#!RS#!RSTX#!OKAY#!#",commands)==0);
    assert(parse("!RST",commands)==0);
    assert(parse("#",commands)==1 && commands[0]==COMMAND_RST);
    assert(parse("!RST#!OK#\r\n",commands)==2);
    assert(commands[0]==COMMAND_RST && commands[1]==COMMAND_OK);
    assert(parse("!garbage!RST#!!!OK#",commands)==2);
    assert(commands[0]==COMMAND_RST && commands[1]==COMMAND_OK);
    command_parser_fsm('!'); command_parser_fsm(0);
    assert(parse("RST#",commands)==0);
    assert(parse("!RST#",commands)==1);
    reset();
    uart_communication_fsm(COMMAND_OK,0,UART_TX_NO_EVENT);
    assert(sends==0);
    uart_communication_fsm(COMMAND_RST,1000,UART_TX_NO_EVENT);
    assert(sends==1 && samples==1 && !strcmp(last_packet,"!ADC=1234#\r\n"));
    assert(uart_communication_get_state()==UART_COMM_WAIT_TX);
    uart_communication_fsm(COMMAND_NONE,1013,UART_TX_COMPLETE);
    adc=3210;
    uart_communication_fsm(COMMAND_RST,2000,UART_TX_NO_EVENT);
    assert(sends==1 && samples==1); /* Duplicate RST does not change snapshot. */
    uart_communication_fsm(COMMAND_NONE,4012,UART_TX_NO_EVENT);
    assert(sends==1);
    uart_communication_fsm(COMMAND_NONE,4013,UART_TX_NO_EVENT);
    assert(sends==2 && samples==1 && !strcmp(last_packet,"!ADC=1234#\r\n"));
    uart_communication_fsm(COMMAND_NONE,4026,UART_TX_COMPLETE);
    uart_communication_fsm(COMMAND_OK,4500,UART_TX_NO_EVENT);
    assert(uart_communication_get_state()==UART_COMM_IDLE);
    uart_communication_fsm(COMMAND_NONE,9000,UART_TX_NO_EVENT);
    assert(sends==2);
    uart_communication_fsm(COMMAND_RST,9100,UART_TX_NO_EVENT);
    assert(samples==2 && sends==3 && !strcmp(last_packet,"!ADC=3210#\r\n"));

    reset();
    tx_ok=0;
    uart_communication_fsm(COMMAND_RST,0,UART_TX_NO_EVENT);
    assert(sends==0 && samples==1 && uart_communication_get_state()==UART_COMM_READY);
    uart_communication_fsm(COMMAND_OK,1,UART_TX_NO_EVENT);
    assert(uart_communication_get_state()==UART_COMM_READY);
    tx_ok=1;
    uart_communication_fsm(COMMAND_NONE,5,UART_TX_NO_EVENT);
    assert(sends==1 && samples==1);
    uart_communication_fsm(COMMAND_OK,6,UART_TX_NO_EVENT);
    assert(uart_communication_get_state()==UART_COMM_WAIT_TX);
    uart_communication_fsm(COMMAND_NONE,18,UART_TX_COMPLETE);
    assert(uart_communication_get_state()==UART_COMM_IDLE);
    uart_communication_fsm(COMMAND_NONE,5000,UART_TX_NO_EVENT);
    assert(sends==1);

    reset();
    uart_communication_fsm(COMMAND_RST,0,UART_TX_NO_EVENT);
    uart_communication_fsm(COMMAND_NONE,99,UART_TX_NO_EVENT);
    assert(aborts==0);
    uart_communication_fsm(COMMAND_NONE,100,UART_TX_NO_EVENT);
    assert(aborts==1 && sends==2 && samples==1 && uart_comm_tx_errors==1);
    uart_communication_fsm(COMMAND_NONE,110,UART_TX_FAILED);
    assert(aborts==2 && sends==3 && samples==1);

    reset(); adc_ok=0;
    uart_communication_fsm(COMMAND_RST,0,UART_TX_NO_EVENT);
    assert(!sends && uart_comm_adc_errors==1 && uart_communication_get_state()==UART_COMM_IDLE);
    adc_ok=1; adc=4096;
    uart_communication_fsm(COMMAND_RST,1,UART_TX_NO_EVENT);
    assert(!sends && uart_comm_adc_errors==2);
    for(i=0;i<2;++i) {
        reset(); adc=i?4095:0;
        uart_communication_fsm(COMMAND_RST,0,UART_TX_NO_EVENT);
        assert(!strcmp(last_packet,i?"!ADC=4095#\r\n":"!ADC=0#\r\n"));
    }

    reset();
    uart_communication_fsm(COMMAND_RST,UINT32_MAX-1020U,UART_TX_NO_EVENT);
    uart_communication_fsm(COMMAND_NONE,UINT32_MAX-1000U,UART_TX_COMPLETE);
    uart_communication_fsm(COMMAND_NONE,1998,UART_TX_NO_EVENT);
    assert(sends==1);
    uart_communication_fsm(COMMAND_NONE,1999,UART_TX_NO_EVENT);
    assert(sends==2 && samples==1);

    reset();
    /* Noise cannot ACK or request data; a valid request still recovers. */
    for(i=0;i<10000;++i) {
        command_parser_fsm((uint8_t)(i*37U));
        uart_communication_fsm(command_parser_take_command(),i,UART_TX_NO_EVENT);
    }
    assert(sends==0);
    assert(parse("!RST#",commands)==1);
    puts("PASS protocol: strict frames, split/concatenated commands, exact 3s timeout, frozen ADC, ACK/new session, busy/error recovery, wrap");
}
