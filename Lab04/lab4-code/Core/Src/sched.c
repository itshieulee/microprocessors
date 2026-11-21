#include "sched.h"
#include <stddef.h>
#include <limits.h>

typedef struct Task {
    void (*function)(void);
    uint32_t deadline;
    uint32_t period;
    uint32_t id;
    struct Task *next;
} Task;

static Task tasks[SCH_MAX_TASKS];
static Task *head;
static volatile uint32_t ticks;
static uint32_t next_id;
static uint8_t dispatching;
volatile SCH_Error_Code_t Error_code_G;

/* Unsigned modular comparisons also work across the tick counter wrap.
 * All outstanding deadlines must stay within half the counter range.
 */
static uint8_t before(uint32_t a, uint32_t b)
{
    return a != b && (b - a) <= INT32_MAX;
}

static void insert(Task *task)
{
    Task **link = &head;
    /* Equal deadlines preserve registration/release order. */
    while (*link != NULL && !before(task->deadline, (*link)->deadline)) {
        link = &(*link)->next;
    }
    task->next = *link;
    *link = task;
}

void SCH_Init(void)
{
    uint32_t i;
    for (i = 0; i < SCH_MAX_TASKS; ++i) {
        tasks[i] = (Task){0};
    }
    head = NULL;
    ticks = 0;
    next_id = 0;
    dispatching = 0;
    Error_code_G = ERROR_SCH_NO_ERROR;
}

void SCH_Update(void)
{
    /* O(1), no traversal, allocation, deletion or user callback in ISR. */
    ++ticks;
}

uint32_t get_time(void)
{
    return ticks * SCH_TICK_MS;
}

uint32_t SCH_Add_Task(void (*function)(void), uint32_t delay, uint32_t period)
{
    uint32_t i;
    uint32_t j;
    uint8_t duplicate;
    Task *task = NULL;
    if (function == NULL || delay > INT32_MAX || period > INT32_MAX) {
        Error_code_G = ERROR_SCH_INVALID_TASK;
        return NO_TASK_ID;
    }
    for (i = 0; i < SCH_MAX_TASKS; ++i) {
        if (tasks[i].id == NO_TASK_ID) {
            task = &tasks[i];
            break;
        }
    }
    if (task == NULL) {
        Error_code_G = ERROR_SCH_TOO_MANY_TASKS;
        return NO_TASK_ID;
    }
    do {
        if (++next_id == NO_TASK_ID) {
            ++next_id;
        }
        duplicate = 0;
        for (j = 0; j < SCH_MAX_TASKS; ++j) {
            if (tasks[j].id == next_id) {
                duplicate = 1;
                break;
            }
        }
    } while (duplicate);
    task->function = function;
    task->deadline = ticks + delay;
    task->period = period;
    task->id = next_id;
    insert(task);
    return task->id;
}

uint8_t SCH_Delete_Task(uint32_t task_id)
{
    Task **link = &head;
    while (*link != NULL) {
        Task *task = *link;
        if (task->id == task_id) {
            *link = task->next;
            *task = (Task){0};
            return RETURN_NORMAL;
        }
        link = &task->next;
    }
    Error_code_G = ERROR_SCH_CANNOT_DELETE_TASK;
    return RETURN_ERROR;
}

void SCH_Dispatch_Tasks(void)
{
    uint32_t budget = SCH_MAX_TASKS;
    if (dispatching) {
        return;
    }
    dispatching = 1;
    /* Bound each call, retaining any overdue releases for the next call. */
    while (budget-- != 0 && head != NULL && !before(ticks, head->deadline)) {
        Task *task = head;
        void (*function)(void) = task->function;
        head = task->next;
        if (task->period != 0) {
            task->deadline += task->period;
            insert(task);
        } else {
            *task = (Task){0};
        }
        /* No task-pointer use after callback: it may delete/re-add tasks. */
        function();
    }
    dispatching = 0;
}
