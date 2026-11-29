#ifndef INC_SCHEDULER_H_
#define INC_SCHEDULER_H_

#include <stdint.h>

#define SCH_MAX_TASKS 10
#define NO_TASK_ID    0

typedef struct {
    void              (*pTask)(void); // pointer to the task function
    volatile uint32_t Delay;          // remaining ticks (relative to previous task)
    uint32_t          Period;         // period in ticks, 0 = one-shot task
    volatile uint8_t  RunMe;          // flag: task ready to run
    uint32_t          TaskID;         // unique task identifier
} sTask;

/* Exported for inspection in STM32CubeIDE Live Expressions */
extern sTask            SCH_tasks_G[SCH_MAX_TASKS];
extern volatile uint8_t SCH_count;

void     SCH_Init(void);
uint32_t SCH_Add_Task(void (*f)(void), uint32_t delay, uint32_t period);
uint8_t  SCH_Delete_Task(uint32_t id);
void     SCH_Update(void);         // O(1) - called in TIM2 ISR every 10 ms
void     SCH_Dispatch_Tasks(void); // called in while(1)

#endif /* INC_SCHEDULER_H_ */
