#ifndef UART_COMMUNICATION_H
#define UART_COMMUNICATION_H

#include <stdint.h>
#include "command_parser.h"

#define UART_ACK_TIMEOUT_MS 3000U
#define UART_TX_TIMEOUT_MS 100U

typedef enum {
    UART_COMM_IDLE,
    UART_COMM_READY,
    UART_COMM_WAIT_TX,
    UART_COMM_WAIT_ACK
} uart_comm_state_t;

typedef enum {
    UART_TX_NO_EVENT,
    UART_TX_COMPLETE,
    UART_TX_FAILED
} uart_tx_event_t;

typedef struct {
    uint8_t (*read_adc)(uint16_t *value);
    uint8_t (*start_tx)(const uint8_t *data, uint16_t length);
    void (*abort_tx)(void);
} uart_comm_port_t;

extern uint32_t uart_comm_adc_errors;
extern uint32_t uart_comm_tx_errors;
void uart_communication_init(const uart_comm_port_t *port);
void uart_communication_fsm(command_t command, uint32_t now,
                            uart_tx_event_t tx_event);
uart_comm_state_t uart_communication_get_state(void);
uint16_t uart_communication_get_sample(void);

#endif
