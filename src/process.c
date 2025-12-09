#include "header/process/process.h"
#include "header/process/scheduler.h"
#include "header/paging/paging.h"
#include "header/stdlib/string.h"
#include "header/cpu/gdt.h"

struct processManagerState process_manager_state={
    .active={0},
    .active_process_count=0
};
struct ProcessControlBlock _process_list[PROCESS_COUNT_MAX];
int ceil_div(int target,int divisor){
    if(target%divisor==0){
        return target/divisor;
    } else{
        return (target/divisor)+1;
    }
}

struct ProcessControlBlock* process_get_current_running_pcb_pointer(void){
    for (int i = 0; i < PROCESS_COUNT_MAX; i++)
    {
        if((_process_list[i].metadata.state == RUNNING)){
            return &_process_list[i];
        }
    }
    return 0;

}

uint32_t process_list_get_inactive_index(){
    for (int i = 0; i < PROCESS_COUNT_MAX; i++)
    {
        if(!(process_manager_state.active[i])){
            return i;
        }
    }
    return 0;
}

int32_t process_create_user_process(struct EXT2DriverRequest request) {
    int32_t retcode = PROCESS_CREATE_SUCCESS; 
    if (process_manager_state.active_process_count >= PROCESS_COUNT_MAX) {
        retcode = PROCESS_CREATE_FAIL_MAX_PROCESS_EXCEEDED;
        goto exit_cleanup;
    }

    // Ensure entrypoint is not located at kernel's section at higher half
    if ((uint32_t) request.buf >= KERNEL_VIRTUAL_ADDRESS_BASE) {
        retcode = PROCESS_CREATE_FAIL_INVALID_ENTRYPOINT;
        goto exit_cleanup;
    }

    // Check whether memory is enough for the executable and additional frame for user stack
    uint32_t page_frame_count_needed = ceil_div(request.buffer_size + PAGE_FRAME_SIZE, PAGE_FRAME_SIZE);
    if (!paging_allocate_check(page_frame_count_needed) || page_frame_count_needed > PROCESS_PAGE_FRAME_COUNT_MAX) {
        retcode = PROCESS_CREATE_FAIL_NOT_ENOUGH_MEMORY;
        goto exit_cleanup;
    }

    // Process PCB 
    uint32_t p_index = process_list_get_inactive_index();
    struct ProcessControlBlock *new_pcb = &(_process_list[p_index]);

    new_pcb->metadata.pid = p_index;
    process_manager_state.active[p_index]=true;
    process_manager_state.active_process_count++;

    struct PageDirectory *oldpg=paging_get_current_page_directory_addr();
    new_pcb->context.page_directory_virtual_addr=paging_create_new_page_directory();
    paging_allocate_user_page_frame(new_pcb->context.page_directory_virtual_addr,(uint8_t*) 0);
    new_pcb->memory.virtual_addr_used[0]=(uint8_t*) 0;
    paging_allocate_user_page_frame(new_pcb->context.page_directory_virtual_addr,(uint8_t*) 0xBFC00000);
    new_pcb->memory.virtual_addr_used[1]=(uint8_t*) 0xBFC00000;
    new_pcb->memory.page_frame_used_count=2;
    paging_use_page_directory(new_pcb->context.page_directory_virtual_addr);
    // read the file to memory
    uint32_t res_code = read(request);
    if(!!res_code){
        retcode = PROCESS_CREATE_FAIL_FS_READ_FAILURE;
        goto exit_cleanup;
    }
    paging_use_page_directory(oldpg);
    new_pcb->metadata.state = READY;
    
    new_pcb->context.cpu.index.edi = 0;
    new_pcb->context.cpu.index.esi = 0;
    new_pcb->context.cpu.stack.ebp = 0;
    new_pcb->context.cpu.stack.esp = 0xBFFFFFFC;
    new_pcb->context.cpu.general.ebx = 0;
    new_pcb->context.cpu.general.edx = 0;
    new_pcb->context.cpu.general.ecx = 0;
    new_pcb->context.cpu.general.eax = 0;
    
    new_pcb->context.cpu.segment.gs = 0x20 | 0x3; 
    new_pcb->context.cpu.segment.fs = 0x20 | 0x3;
    new_pcb->context.cpu.segment.es = 0x20 | 0x3;
    new_pcb->context.cpu.segment.ds = 0x20 | 0x3;
    
    new_pcb->context.eip = (uint32_t) request.buf; 
    new_pcb->context.cs = 0x18 | 0x3; 
    new_pcb->context.eflags = CPU_EFLAGS_BASE_FLAG | CPU_EFLAGS_FLAG_INTERRUPT_ENABLE;
    new_pcb->context.esp = 0xBFFFFFFC;
    new_pcb->context.ss = 0x20 | 0x3; 
    
    addtoqueue(new_pcb);
exit_cleanup:
    return retcode;
}


