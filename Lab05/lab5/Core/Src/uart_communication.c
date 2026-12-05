#include "uart_communication.h"
#include <stddef.h>
#include <stdio.h>

static uart_comm_port_t io;
static uart_comm_state_t state;
static uint16_t sample;
static uint8_t packet[20];
static uint16_t packet_length;
static uint32_t sent_at;
static uint32_t tx_started_at;
static uint8_t ack_received;
static uint8_t has_transmitted;
uint32_t uart_comm_adc_errors;
uint32_t uart_comm_tx_errors;

void uart_communication_init(const uart_comm_port_t *port)
{
    io = port != NULL ? *port : (uart_comm_port_t){0};
    state = UART_COMM_IDLE;
    sample = 0;
    packet_length = 0;
    sent_at = tx_started_at = 0;
    ack_received = has_transmitted = 0;
    uart_comm_adc_errors = uart_comm_tx_errors = 0;
}

void uart_communication_fsm(command_t command, uint32_t now,
                            uart_tx_event_t tx_event)
{
    if (state == UART_COMM_IDLE) {
        int size;
        if (command != COMMAND_RST) {
            return;
        }
        /* One ADC sample per transaction, never per retransmission. */
        if (io.read_adc == NULL || !io.read_adc(&sample) || sample > 4095U) {
            ++uart_comm_adc_errors;
            return;
        }
        size = snprintf((char *)packet, sizeof(packet), "!ADC=%u#\r\n",
                        (unsigned)sample);
        if (size < 0 || (unsigned)size >= sizeof(packet)) {
            ++uart_comm_tx_errors;
            return;
        }
        packet_length = (uint16_t)size;
        ack_received = has_transmitted = 0;
        state = UART_COMM_READY;
        /* Ignore a stale completion from before this transaction. */
        tx_event = UART_TX_NO_EVENT;
    } else if (command == COMMAND_OK && has_transmitted) {
        ack_received = 1;
    }

    if (state == UART_COMM_WAIT_TX) {
        if (tx_event == UART_TX_COMPLETE) {
            sent_at = now;
            state = ack_received ? UART_COMM_IDLE : UART_COMM_WAIT_ACK;
        } else if (tx_event == UART_TX_FAILED ||
                   (uint32_t)(now - tx_started_at) >= UART_TX_TIMEOUT_MS) {
            if (io.abort_tx != NULL) {
                io.abort_tx();
            }
            ++uart_comm_tx_errors;
            state = ack_received ? UART_COMM_IDLE : UART_COMM_READY;
        }
    }
    if (state == UART_COMM_WAIT_ACK) {
        if (ack_received) {
            state = UART_COMM_IDLE;
        } else if ((uint32_t)(now - sent_at) >= UART_ACK_TIMEOUT_MS) {
            state = UART_COMM_READY;
        }
    }
    if (state == UART_COMM_READY) {
        if (ack_received) {
            state = UART_COMM_IDLE;
        } else if (io.start_tx != NULL && io.start_tx(packet, packet_length)) {
            has_transmitted = 1;
            tx_started_at = now;
            state = UART_COMM_WAIT_TX;
        }
    }
    /* RST while active is ignored: ACK must end the current transaction. */
}

uart_comm_state_t uart_communication_get_state(void)
{
    return state;
}

uint16_t uart_communication_get_sample(void)
{
    return sample;
}
