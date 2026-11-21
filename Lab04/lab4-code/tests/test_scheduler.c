#include <assert.h>
#include <stdio.h>
#include "../Core/Src/sched.c"

static unsigned calls[5], order[1000], used;
static uint32_t self_id, victim_id;
static void a(void) { ++calls[0]; order[used++] = 0; }
static void b(void) { ++calls[1]; order[used++] = 1; }
static void c(void) { ++calls[2]; }
static void d(void) { ++calls[3]; }
static void e(void) { ++calls[4]; }
static void reset(void)
{
    unsigned i;
    SCH_Init();
    for (i = 0; i < 5; ++i) calls[i] = 0;
    used = 0;
}
static void advance(unsigned n)
{
    while (n--) { SCH_Update(); SCH_Dispatch_Tasks(); }
}
static void remove_self(void)
{
    assert(SCH_Delete_Task(self_id) == RETURN_NORMAL);
    assert(SCH_Delete_Task(victim_id) == RETURN_NORMAL);
    assert(SCH_Add_Task(a, 0, 0) != 0);
    SCH_Dispatch_Tasks(); /* Recursive dispatch is ignored. */
}

int main(void)
{
    unsigned i;
    uint32_t ids[SCH_MAX_TASKS];
    reset(); advance(100); /* empty queue is valid */
    assert(get_time() == 1000);
    reset();
    assert(SCH_Add_Task(a, 0, 0));
    SCH_Dispatch_Tasks(); SCH_Dispatch_Tasks(); advance(3);
    assert(calls[0] == 1);
    reset();
    assert(SCH_Add_Task(a, 3, 0));
    advance(2); assert(calls[0] == 0);
    advance(1); assert(calls[0] == 1);
    reset();
    SCH_Add_Task(a, 10, 50); SCH_Add_Task(b, 10, 100);
    SCH_Add_Task(c, 10, 150); SCH_Add_Task(d, 10, 200);
    SCH_Add_Task(e, 10, 250);
    advance(1009);
    assert(calls[0] == 20 && calls[1] == 10 && calls[2] == 7);
    assert(calls[3] == 5 && calls[4] == 4);
    assert(order[0] == 0 && order[1] == 1);
    reset();
    SCH_Add_Task(a, 2, 2); SCH_Add_Task(b, 3, 3);
    for (i = 0; i < 12; ++i) SCH_Update();
    SCH_Dispatch_Tasks();
    { unsigned expected[] = {0,1,0,1,0,0,1,0,1,0};
      assert(used == 10);
      for(i = 0; i < used; ++i) assert(order[i] == expected[i]); }
    assert(calls[0] == 6 && calls[1] == 4);
    reset();
    for (i = 0; i < SCH_MAX_TASKS; ++i) { ids[i] = SCH_Add_Task(a, 10, 0); assert(ids[i]); }
    assert(SCH_Add_Task(a, 10, 0) == 0);
    assert(Error_code_G == ERROR_SCH_TOO_MANY_TASKS);
    assert(SCH_Delete_Task(ids[15]) == RETURN_NORMAL);
    assert(SCH_Delete_Task(ids[15]) == RETURN_ERROR);
    assert(SCH_Add_Task(b, 5, 0));
    advance(10); assert(calls[0] == 39 && calls[1] == 1);
    reset();
    assert(SCH_Add_Task(NULL, 1, 1) == 0);
    assert(SCH_Add_Task(a, UINT32_MAX, 1) == 0);
    assert(SCH_Add_Task(a, 1, UINT32_MAX) == 0);
    assert(SCH_Delete_Task(0) == RETURN_ERROR);
    reset();
    self_id = SCH_Add_Task(remove_self, 1, 1);
    victim_id = SCH_Add_Task(b, 1, 1);
    advance(10); assert(calls[0] == 1 && calls[1] == 0);
    reset();
    ticks = UINT32_MAX - 2;
    SCH_Add_Task(a, 2, 2); SCH_Add_Task(b, 4, 0);
    advance(6); assert(calls[0] == 3 && calls[1] == 1);
    reset(); next_id = UINT32_MAX - 1;
    assert(SCH_Add_Task(a, 1, 0) == UINT32_MAX);
    assert(SCH_Add_Task(a, 1, 0) == 1);
    reset();
    SCH_Add_Task(c, 1, 1);
    for (i = 0; i < 1000; ++i) SCH_Update();
    SCH_Dispatch_Tasks(); assert(calls[2] == SCH_MAX_TASKS);
    for (i = 0; i < 30; ++i) SCH_Dispatch_Tasks();
    assert(calls[2] == 1000); /* No uint8 RunMe overflow or dropped releases. */
    puts("PASS: empty, one-shot, exact timing, five periods, ordering, backlog, capacity, delete, invalid input, callback mutation, tick/ID wrap");
}
