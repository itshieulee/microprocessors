#include "command_parser.h"
#include <string.h>

typedef enum { PARSER_WAIT_START, PARSER_PAYLOAD } parser_state_t;
static parser_state_t state;
static uint8_t payload[3];
static uint8_t length;
uint8_t command_flag;
command_t command_data;

void command_parser_init(void)
{
    state = PARSER_WAIT_START;
    length = 0;
    command_flag = 0;
    command_data = COMMAND_NONE;
}

void command_parser_fsm(uint8_t byte)
{
    if (byte == '!') {
        state = PARSER_PAYLOAD;
        length = 0;
        return;
    }
    if (state != PARSER_PAYLOAD) {
        return;
    }
    if (byte == '#') {
        command_t result = COMMAND_NONE;
        if (length == 3 && memcmp(payload, "RST", 3) == 0) {
            result = COMMAND_RST;
        } else if (length == 2 && memcmp(payload, "OK", 2) == 0) {
            result = COMMAND_OK;
        }
        state = PARSER_WAIT_START;
        length = 0;
        if (result != COMMAND_NONE) {
            command_data = result;
            command_flag = 1;
        }
        return;
    }
    if (length >= sizeof(payload)) {
        /* Reject overlong frames; a new '!' always resynchronizes. */
        state = PARSER_WAIT_START;
        length = 0;
        return;
    }
    payload[length++] = byte;
}

command_t command_parser_take_command(void)
{
    command_t result = command_flag ? command_data : COMMAND_NONE;
    command_flag = 0;
    command_data = COMMAND_NONE;
    return result;
}
