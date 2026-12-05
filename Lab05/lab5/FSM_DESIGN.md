# Lab 5 FSM design

## Command parser (main context, one byte at a time)

```mermaid
stateDiagram-v2
    [*] --> WAIT_START
    WAIT_START --> PAYLOAD: ! / length = 0
    WAIT_START --> WAIT_START: other byte / ignore
    PAYLOAD --> PAYLOAD: ! / restart payload
    PAYLOAD --> PAYLOAD: ordinary byte and length < 3 / append
    PAYLOAD --> WAIT_START: ordinary byte and length >= 3 / reject
    PAYLOAD --> WAIT_START: # / emit RST or OK only on exact match
```

`!RST#` emits COMMAND_RST; `!OK#` emits COMMAND_OK. Unknown, empty or overlong
frames emit nothing. Main consumes command_flag/command_data immediately after
each byte. A receive overflow or UART error resets the parser and discards queued
fragments; the next complete frame can be parsed again.

## UART communication (main context)

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> READY: RST and ADC success / cache sample and packet
    IDLE --> IDLE: other command or ADC failure
    READY --> WAIT_TX: UART accepts cached packet
    READY --> READY: UART busy
    WAIT_TX --> WAIT_ACK: TX complete / start 3000 ms ACK timer
    WAIT_TX --> IDLE: TX complete and early OK remembered
    WAIT_TX --> READY: TX failure or 100 ms TX timeout / abort TX
    WAIT_ACK --> READY: 3000 ms elapsed without OK / same cached packet
    WAIT_ACK --> IDLE: OK / stop retransmitting
```

The callback starts asynchronous TX and returns; it never waits for UART. An OK
received during WAIT_TX is remembered and applied after completion so the cached
packet cannot be overwritten during transmission. If TX aborts after an early OK,
the FSM also returns to IDLE. A duplicate RST while active is ignored. A fresh RST
after IDLE starts a new ADC sample. Elapsed-time subtraction uses uint32_t to handle
the HAL millisecond counter wrapping.
