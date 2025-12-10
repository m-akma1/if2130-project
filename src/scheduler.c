#include "header/process/scheduler.h"
#include "header/stdlib/string.h"
struct ProcessControlBlock* queue[PROCESS_COUNT_MAX];
int head;
int tail;
//it use round robbin queue
//maybe add priority later

/**
 * Read all general purpose register values and set control register.
 * Resume the execution flow back to ctx.eip and ctx.eflags
 * 
 * @note          Implemented in assembly
 * @param context Target context to switch into
 */
__attribute__((noreturn)) extern void process_context_switch(struct Context ctx);



/* --- Scheduler --- */
/**
 * Initialize scheduler before executing init process 
 */
void scheduler_init(void){
    activate_timer_interrupt();
    head=0;
    tail=0;    
    for(int i = 0; i < PROCESS_COUNT_MAX; i++){
        queue[i] = NULL;
    }
}

void timeInterrupt(struct InterruptFrame frame){
    struct Context ctx={
        .cpu=frame.cpu,
        .eip=frame.int_stack.eip,
        .cs=frame.int_stack.cs,
        .eflags=frame.int_stack.eflags,
        .esp=frame.cpu.stack.esp,  // User ESP (set by intsetup.s for interprivilege)
        .ss=0x20 | 0x3,
        .page_directory_virtual_addr=paging_get_current_page_directory_addr()

    };
    scheduler_save_context_to_current_running_pcb(ctx);
    addtoqueue(queue[head]);
    pic_ack(IRQ_TIMER);
    scheduler_switch_to_next_process();
}

/**
 * Save context to current running process
 * 
 * @param ctx Context to save to current running process control block
 */
void scheduler_save_context_to_current_running_pcb(struct Context ctx){
    struct ProcessControlBlock *pcb = queue[head];
    memcpy(&(pcb->context), &ctx, sizeof(struct Context));
}

void addtoqueue(struct ProcessControlBlock *pcb){
    int next_tail = (tail+1) % (PROCESS_COUNT_MAX);
    if(next_tail == head) {
        return;
    }
    queue[tail] = pcb;
    tail = next_tail;
}
/**
 * Trigger the scheduler algorithm and context switch to new process
 */
__attribute__((noreturn)) void scheduler_switch_to_next_process(void){
    queue[head]->metadata.state=READY;
    int temp=(head+1)%PROCESS_COUNT_MAX;
    if(queue[temp] != NULL) {
        while (queue[temp]->metadata.state!=READY) temp=(temp+1)%PROCESS_COUNT_MAX;
        queue[head]=NULL;
        head=temp;
    }
    struct ProcessControlBlock* pcb=queue[head];
    pcb->metadata.state=RUNNING;
    paging_use_page_directory(pcb->context.page_directory_virtual_addr);
    process_context_switch(pcb->context);
}

