#ifndef INC_INPUT_READING_H_
#define INC_INPUT_READING_H_

#include <stdint.h>

void input_init(void);
void button_reading(void);
unsigned char is_button_pressed(uint8_t index);
unsigned char is_button_pressed_1s(unsigned char index);
void fsm_for_input_processing(void);

#endif /* INC_INPUT_READING_H_ */

