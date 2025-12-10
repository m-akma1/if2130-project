#ifndef _SCHEDULER_H
#define _SCHEDULER_H
#include "../cpu/interrupt.h"
#include "process.h"
#include "timer.h"
/**
 * @brief Restore CPU registers and resume execution at the supplied context.
 *
 * @note Implemented in assembly; never returns to the caller.
 */
__attribute__((noreturn)) extern void process_context_switch(struct Context ctx);

/**
 * @brief PIT interrupt handler that snapshots the running task and rotates the queue.
 */
void timeInterrupt(struct InterruptFrame frame);

/**
 * @brief Append a PCB to the scheduler queue (best-effort; drops when full).
 */
void addtoqueue(struct ProcessControlBlock *pcb);

/* --- Scheduler --- */
/**
 * @brief Initialize scheduler state prior to running the first process.
 */
void scheduler_init(void); 

/**
 * @brief Persist the CPU context of the currently running process.
 *
 * @param ctx Snapshot captured from the interrupt stack frame.
 */
void scheduler_save_context_to_current_running_pcb(struct Context ctx);

/**
 * @brief Pick the next READY PCB and jump into it via context switch.
 */
__attribute__((noreturn)) void scheduler_switch_to_next_process(void);

#endif