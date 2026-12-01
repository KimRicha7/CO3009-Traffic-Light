#include "scheduler.h"
#include "main.h"

sTask            SCH_tasks_G[SCH_MAX_TASKS];
volatile uint8_t SCH_count = 0;

static uint32_t s_next_task_id = 1;

static void sch_clear_slot(uint8_t index) {
    SCH_tasks_G[index].pTask  = 0;
    SCH_tasks_G[index].Delay  = 0;
    SCH_tasks_G[index].Period = 0;
    SCH_tasks_G[index].RunMe  = 0;
    SCH_tasks_G[index].TaskID = NO_TASK_ID;
}

static uint32_t sch_allocate_id(void) {
    uint32_t id = s_next_task_id++;
    if (s_next_task_id == NO_TASK_ID) {
        s_next_task_id = 1;
    }
    return id;
}

/*
 * Internal helper: insert a task into the sorted relative-delay array.
 * Preserves TaskID when periodic tasks are re-added in SCH_Dispatch_Tasks.
 */
static uint32_t sch_insert_task(void (*f)(void), uint32_t delay, uint32_t period, uint32_t task_id) {
    if (f == 0 || SCH_count >= SCH_MAX_TASKS) {
        return NO_TASK_ID;
    }

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    uint8_t  insert_idx = 0;
    uint32_t rel_delay  = delay;

    /* Find insertion point so list remains sorted by run time */
    while (insert_idx < SCH_count && rel_delay >= SCH_tasks_G[insert_idx].Delay) {
        rel_delay -= SCH_tasks_G[insert_idx].Delay;
        insert_idx++;
    }

    /* Shift tasks from insert_idx..SCH_count-1 one position to the right */
    for (uint8_t j = SCH_count; j > insert_idx; j--) {
        SCH_tasks_G[j] = SCH_tasks_G[j - 1];
    }

    /* Insert the new task at insert_idx with relative delay */
    SCH_tasks_G[insert_idx].pTask  = f;
    SCH_tasks_G[insert_idx].Delay  = rel_delay;
    SCH_tasks_G[insert_idx].Period = period;
    SCH_tasks_G[insert_idx].RunMe  = (insert_idx == 0 && rel_delay == 0) ? 1 : 0;
    SCH_tasks_G[insert_idx].TaskID = task_id;

    /* Adjust the relative Delay of the task immediately after the inserted task */
    if (insert_idx < SCH_count) {
        SCH_tasks_G[insert_idx + 1].Delay -= rel_delay;
    }

    SCH_count++;

    if (!primask) {
        __enable_irq();
    }

    return task_id;
}

void SCH_Init(void) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    for (uint8_t i = 0; i < SCH_MAX_TASKS; i++) {
        sch_clear_slot(i);
    }
    SCH_count      = 0;
    s_next_task_id = 1;

    if (!primask) {
        __enable_irq();
    }
}

uint32_t SCH_Add_Task(void (*f)(void), uint32_t delay, uint32_t period) {
    if (f == 0 || SCH_count >= SCH_MAX_TASKS) {
        return NO_TASK_ID;
    }
    uint32_t new_id = sch_allocate_id();
    return sch_insert_task(f, delay, period, new_id);
}

uint8_t SCH_Delete_Task(uint32_t id) {
    if (id == NO_TASK_ID || SCH_count == 0) {
        return 0;
    }

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    uint8_t found_idx = SCH_MAX_TASKS;
    for (uint8_t i = 0; i < SCH_count; i++) {
        if (SCH_tasks_G[i].TaskID == id) {
            found_idx = i;
            break;
        }
    }

    if (found_idx == SCH_MAX_TASKS) {
        if (!primask) {
            __enable_irq();
        }
        return 0;
    }

    /* Pass remaining relative Delay of deleted task to its immediate successor */
    if (found_idx + 1 < SCH_count) {
        SCH_tasks_G[found_idx + 1].Delay += SCH_tasks_G[found_idx].Delay;
    }

    /* Shift remaining tasks left to close the gap */
    for (uint8_t j = found_idx; j < SCH_count - 1; j++) {
        SCH_tasks_G[j] = SCH_tasks_G[j + 1];
    }
    sch_clear_slot(SCH_count - 1);
    SCH_count--;

    /* If a new task is now at head with Delay == 0, mark it ready */
    if (SCH_count > 0 && SCH_tasks_G[0].Delay == 0) {
        SCH_tasks_G[0].RunMe = 1;
    }

    if (!primask) {
        __enable_irq();
    }

    return 1;
}

/*
 * O(1) update function called inside the 10 ms timer ISR.
 * Only touches index 0 at the head of the sorted task list.
 */
void SCH_Update(void) {
    if (SCH_count == 0) {
        return;
    }
    if (SCH_tasks_G[0].Delay > 0) {
        SCH_tasks_G[0].Delay--;
    }
    if (SCH_tasks_G[0].Delay == 0) {
        SCH_tasks_G[0].RunMe = 1;
    }
}

/*
 * Dispatches ready tasks in while(1).
 * Periodic tasks (Period > 0) are re-inserted with Delay = Period.
 * One-shot tasks (Period == 0) are not re-inserted.
 */
void SCH_Dispatch_Tasks(void) {
    while (SCH_count > 0 && SCH_tasks_G[0].RunMe > 0) {
        uint32_t primask = __get_PRIMASK();
        __disable_irq();

        sTask head_task = SCH_tasks_G[0];

        /* Remove head task by shifting remaining tasks left */
        for (uint8_t i = 0; i < SCH_count - 1; i++) {
            SCH_tasks_G[i] = SCH_tasks_G[i + 1];
        }
        sch_clear_slot(SCH_count - 1);
        SCH_count--;

        /* If the new head task also expires on this exact tick (Delay == 0), mark RunMe */
        if (SCH_count > 0 && SCH_tasks_G[0].Delay == 0) {
            SCH_tasks_G[0].RunMe = 1;
        }

        if (!primask) {
            __enable_irq();
        }

        /* Re-add periodic tasks with the same TaskID; one-shot tasks (Period == 0) are dropped */
        if (head_task.Period > 0) {
            sch_insert_task(head_task.pTask, head_task.Period, head_task.Period, head_task.TaskID);
        }

        /* Execute task function with interrupts enabled */
        if (head_task.pTask != 0) {
            (*head_task.pTask)();
        }
    }
}
