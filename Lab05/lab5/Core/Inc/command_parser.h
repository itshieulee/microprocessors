#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include <stdint.h>

typedef enum {
    COMMAND_NONE = 0,
    COMMAND_RST,
    COMMAND_OK
} command_t;

/* Main-context parser. Feed each received byte, then consume its event. */
extern uint8_t command_flag;
extern command_t command_data;
void command_parser_init(void);
void command_parser_fsm(uint8_t byte);
command_t command_parser_take_command(void);

#endif
