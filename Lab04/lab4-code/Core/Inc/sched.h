#ifndef INC_SCHED_H_
#define INC_SCHED_H_

#include <stdint.h>

#define SCH_MAX_TASKS 40U
#define SCH_TICK_MS 10U
#define NO_TASK_ID 0U
#define RETURN_NORMAL 0U
#define RETURN_ERROR 1U

typedef enum {
    ERROR_SCH_NO_ERROR = 0,
    ERROR_SCH_TOO_MANY_TASKS = 1,
    ERROR_SCH_CANNOT_DELETE_TASK = 2,
    ERROR_SCH_INVALID_TASK = 3
} SCH_Error_Code_t;

extern volatile SCH_Error_Code_t Error_code_G;

/* Init, add, delete and dispatch belong to main context only.
 * Update belongs to the 10 ms timer ISR only. Tasks must not block.
 * Delay/period are ticks, limited to INT32_MAX. Zero period is one-shot.
 * Dispatch must be serviced at least once per INT32_MAX ticks.
 */
void SCH_Init(void);
void SCH_Update(void);
void SCH_Dispatch_Tasks(void);
uint32_t SCH_Add_Task(void (*function)(void), uint32_t delay, uint32_t period);
uint8_t SCH_Delete_Task(uint32_t task_id);
uint32_t get_time(void); /* milliseconds, wraps as uint32_t */

#endif
